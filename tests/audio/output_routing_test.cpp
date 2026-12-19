#include "audio/AudioEngine.h"
#include "audio/OfflineRenderer.h"
#include "control/CommandDispatcher.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <iostream>
#include <thread>

namespace cuedeck::audio
{
struct AudioEngineTestAccess
{
  /** Simula aboutToStart: sem scratchReady o callback devolve silêncio (protecção RT). */
  static void initialise(AudioEngine& engine)
  {
    engine.ensureScratchCapacity(512, 48000);
    engine.currentSampleRate = 48000;
    engine.currentBlockSize = 256;
    engine.primaryDeviceOpen.store(true);
  }
  static void render(AudioEngine& engine, juce::AudioBuffer<float>& output)
  {
    engine.audioDeviceIOCallbackWithContext(nullptr, 0, output.getArrayOfWritePointers(),
                                            output.getNumChannels(), output.getNumSamples(), {});
  }
  static juce::CriticalSection& engineLock(AudioEngine& engine) { return engine.lock; }
};

} // namespace cuedeck::audio

void openTestPrimaryDevice(cuedeck::audio::AudioEngine& engine)
{
  cuedeck::audio::AudioEngineTestAccess::initialise(engine);
}

void renderTestBlock(cuedeck::audio::AudioEngine& engine, juce::AudioBuffer<float>& output)
{
  cuedeck::audio::AudioEngineTestAccess::render(engine, output);
}

int runCueInteractionChecks();
int runPadsInspectorChecks();
int runMainComponentChecks();
int runVst3OutputChainChecks();
int runOutputRoutingTests();

int runAllTests(int argc, char** argv)
{
  if (argc > 1 && juce::String(argv[1]) == "--ui") return runCueInteractionChecks();
  if (argc > 1 && juce::String(argv[1]) == "--pads") return runPadsInspectorChecks();
  if (argc > 1 && juce::String(argv[1]) == "--maincomp") return runMainComponentChecks();
  if (argc > 1 && juce::String(argv[1]) == "--vst3") return runVst3OutputChainChecks();
  return runOutputRoutingTests();
}

int main(int argc, char** argv)
{
  juce::ScopedJuceInitialiser_GUI initialiser;
  return runAllTests(argc, argv);
}

int runOutputRoutingTests()
{
  const juce::TemporaryFile fixture(".wav");
  juce::String error;
  if (! cuedeck::audio::renderSineWav(fixture.getFile(), 440.0, 1.0, 48000, error)) return 1;

  cuedeck::audio::AudioEngine engine;
  cuedeck::audio::AudioEngineTestAccess::initialise(engine);
  auto project = cuedeck::persistence::ProjectStore::makeBlankProject();
  for (auto& bus : project.buses) bus.gainDb = 0.0;
  engine.setBuses(project.buses);
  engine.setRouting({ { "bus.pa", "dev.slot.0", "Test", { 0, 1 } },
                      { "bus.palco", "dev.slot.0", "Test", { 2, 3 } } });
  cuedeck::audio::PlayRegion region;
  region.startSec = 0.1;
  region.endSec = 0.2;
  region.loop = true;
  if (! engine.playFileToOutputs(fixture.getFile(), { { "bus.pa", 0.0 }, { "bus.palco", -6.0 } },
                                 "Same name", 0.0, "cue-a", region, error)) return 2;

  juce::AudioBuffer<float> output(4, 256);
  cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  if (output.getMagnitude(0, 256) < 0.1f) return 3;
  const float ratio = (float) std::pow(10.0, -6.0 / 20.0);
  for (int sample = 0; sample < 256; ++sample)
    if (std::abs(output.getSample(2, sample) - output.getSample(0, sample) * ratio) > 1.0e-5f
        || std::abs(output.getSample(3, sample) - output.getSample(1, sample) * ratio) > 1.0e-5f) return 4;

  auto voices = engine.getVoiceSnapshots();
  if (voices.size() != 1 || voices[0].cueId != "cue-a" || ! voices[0].loop
      || std::abs(voices[0].lengthSec - 0.1) > 1.0e-5 || voices[0].positionSec >= 0.1) return 5;
  engine.pauseResumeCue("cue-a");
  cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  if (output.getMagnitude(0, 256) != 0.0f || engine.getVoiceSnapshots()[0].playing) return 6;
  engine.pauseResumeCue("cue-a");
  cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  if (output.getMagnitude(0, 256) < 0.1f) return 7;
  engine.setCueLoop("cue-a", false);
  if (engine.getVoiceSnapshots()[0].loop) return 8;
  engine.stopCue("cue-a");
  for (int block = 0; block < 24; ++block) cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  if (! engine.getVoiceSnapshots().empty()) return 9;

  if (engine.playFileToOutputs(fixture.getFile(), { { "bus.preview", 0.0 } },
                               "Missing output", 0.0, "cue-b", {}, error)
      || ! engine.getVoiceSnapshots().empty()) return 10;

  // PREVIEW por role (id diferente de bus.preview) nunca pode vazar para o PA.
  {
    auto previewProject = cuedeck::persistence::ProjectStore::makeBlankProject();
    for (auto& bus : previewProject.buses) bus.gainDb = 0.0;
    cuedeck::persistence::BusDefinition headphones;
    headphones.id = "bus.headphones";
    headphones.name = "Auscultadores";
    headphones.role = "Preview";
    headphones.gainDb = 0.0;
    previewProject.buses.push_back(headphones);
    engine.setBuses(previewProject.buses);
    engine.setRouting({});
    if (! engine.playFileToOutputs(fixture.getFile(), { { "bus.headphones", 0.0 } },
                                   "Preview role", 0.0, "cue-preview-role", {}, error))
      return 16;
    juce::AudioBuffer<float> previewOut(4, 256);
    cuedeck::audio::AudioEngineTestAccess::render(engine, previewOut);
    if (previewOut.getMagnitude(0, 256) != 0.0f || previewOut.getMagnitude(1, 256) != 0.0f)
      return 17;
    engine.stopCue("cue-preview-role");
    for (int block = 0; block < 24; ++block)
      cuedeck::audio::AudioEngineTestAccess::render(engine, previewOut);
    engine.setRouting({ { "bus.headphones", "dev.wasapi.default", "Auscultadores", { 0, 1 } } });
    if (engine.playFileToOutputs(fixture.getFile(), { { "bus.headphones", 0.0 } },
                                 "Preview wasapi", 0.0, "cue-preview-wasapi", {}, error)
        || ! engine.getVoiceSnapshots().empty())
      return 18;
  }
  engine.setBuses(project.buses);
  engine.setRouting({ { "bus.pa", "dev.slot.0", "Test", { 0, 1 } },
                      { "bus.palco", "dev.slot.0", "Test", { 2, 3 } } });

  // Migração legada no motor: dev.primary continua a resolver para o master.
  {
    engine.setRouting({ { "bus.pa", "dev.primary", "Test", { 0, 1 } } });
    if (! engine.playFileToOutputs(fixture.getFile(), { { "bus.pa", 0.0 } },
                                   "Legacy primary", 0.0, "cue-legacy", {}, error))
      return 21;
    juce::AudioBuffer<float> legacyOut(2, 256);
    cuedeck::audio::AudioEngineTestAccess::render(engine, legacyOut);
    if (legacyOut.getMagnitude(0, 256) < 0.1f)
      return 22;
    engine.stopCue("cue-legacy");
    for (int block = 0; block < 24; ++block)
      cuedeck::audio::AudioEngineTestAccess::render(engine, legacyOut);
  }

  engine.setRouting({ { "bus.pa", "dev.slot.0", "Test", { 0, 1 } },
                      { "bus.palco", "dev.slot.0", "Test", { 2, 3 } } });

  cuedeck::persistence::CueDefinition tc;
  tc.id = "suspended";
  tc.type = "Timecode";
  tc.mediaPath = "01:00:00:00";
  project.cues = { tc };
  cuedeck::persistence::ProjectStore store;
  cuedeck::cues::CueScheduler scheduler;
  cuedeck::control::CommandDispatcher dispatcher;
  dispatcher.bind(scheduler, engine, store);
  dispatcher.setGoDebounceMs(0); // teste: GO consecutivos sem intervalo mínimo
  cuedeck::persistence::CueDefinition audio;
  audio.id = "first";
  audio.name = "Same name";
  audio.mediaPath = fixture.getFile().getFullPathName();
  audio.gainDb = -6.0;
  audio.startSec = 0.1;
  audio.endSec = 0.2;
  audio.loop = true;
  audio.busSends = { { "bus.pa", -6.0 }, { "bus.palco", -12.0 } };
  project.cues = { audio, audio };
  project.cues[1].id = "second";
  store.setProject(project);
  scheduler.setCues(project.cues);
  dispatcher.dispatch(cuedeck::control::Command::Go);
  cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  voices = engine.getVoiceSnapshots();
  // Fixture renderSineWav usa ganho 0.2; voice −6 dB × send −6 dB → pico ≈ 0.0502.
  if (voices.size() != 1 || voices[0].cueId != "first"
      || output.getMagnitude(0, 256) < 0.04f || output.getMagnitude(0, 256) > 0.07f)
  {
    std::cerr << "return12 voices=" << voices.size()
              << " cueId=" << (voices.empty() ? juce::String("-") : voices[0].cueId)
              << " mag0=" << output.getMagnitude(0, 256)
              << " err=" << dispatcher.getLastError() << "\n";
    return 12;
  }
  for (int sample = 0; sample < 256; ++sample)
    if (std::abs(output.getSample(2, sample) - output.getSample(0, sample) * ratio) > 1.0e-5f) return 13;
  dispatcher.stopCue("first");
  for (int block = 0; block < 24; ++block) cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  voices = engine.getVoiceSnapshots();
  // Both cues use same media file, so stopping first stops the shared voice
  if (voices.size() != 0) return 14;
  // Need to re-dispatch for second cue since it's a separate cue
  dispatcher.dispatch(cuedeck::control::Command::Go);
  cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  voices = engine.getVoiceSnapshots();
  if (voices.size() != 1 || voices[0].cueId != "second") return 14;
  dispatcher.stopCue("second");
  for (int block = 0; block < 24; ++block) cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  auto fade = audio;
  fade.id = "fade";
  fade.type = "Fade";
  fade.durationSec = 0.01;
  fade.fadeSec = 0.01;
  fade.busSends = { { "bus.pa", -9.0 }, { "bus.palco", -18.0 } };
  project.cues = { fade };
  store.setProject(project);
  scheduler.setCues(project.cues);
  dispatcher.dispatch(cuedeck::control::Command::Go);
  for (int block = 0; block < 4; ++block) cuedeck::audio::AudioEngineTestAccess::render(engine, output);
  if (std::abs(engine.getBusGainDb("bus.pa") + 9.0) > 0.01
      || std::abs(engine.getBusGainDb("bus.palco") + 18.0) > 0.01) return 15;
  project.cues = { tc };
  store.setProject(project);
  scheduler.setCues(project.cues);
  dispatcher.setTimecodeEnabled(false);
  bool called = false;
  dispatcher.onTimecodeCue = [&](const auto&) { called = true; };
  dispatcher.dispatch(cuedeck::control::Command::Go);
  if (called || dispatcher.getLastError().isEmpty() || scheduler.standbyIndex() != 0) return 11;

  // AUDIO-04: o callback não espera se a UI detém o lock — silêncio + miss.
  {
    const auto missesBefore = engine.getAudioLockMissCount();
    std::atomic<bool> lockHeld { false };
    std::atomic<bool> releaseLock { false };
    std::thread holder([&engine, &lockHeld, &releaseLock]
    {
      const juce::ScopedLock sl(cuedeck::audio::AudioEngineTestAccess::engineLock(engine));
      lockHeld.store(true, std::memory_order_release);
      while (! releaseLock.load(std::memory_order_acquire))
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    });
    while (! lockHeld.load(std::memory_order_acquire))
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    juce::AudioBuffer<float> lockedOut(4, 256);
    cuedeck::audio::AudioEngineTestAccess::render(engine, lockedOut);
    if (engine.getAudioLockMissCount() <= missesBefore)
    {
      releaseLock.store(true, std::memory_order_release);
      holder.join();
      return 19;
    }
    if (lockedOut.getMagnitude(0, 256) != 0.0f)
    {
      releaseLock.store(true, std::memory_order_release);
      holder.join();
      return 20;
    }
    releaseLock.store(true, std::memory_order_release);
    holder.join();
  }

  std::cout << "output_routing_ok\n";
  return 0;
}
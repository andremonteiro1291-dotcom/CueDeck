#include "audio/AudioEngine.h"
#include "audio/OfflineRenderer.h"

#include <cmath>
#include <iostream>

void openTestPrimaryDevice(cuedeck::audio::AudioEngine& engine);
void renderTestBlock(cuedeck::audio::AudioEngine& engine, juce::AudioBuffer<float>& output);

namespace
{
constexpr int kSkipped = 77;

// Efeitos com processamento audível na configuração de origem; a reverb vem primeiro
// porque um compressor/limitador pode ser transparente para um seno de baixo nível.
juce::File findInstalledEffect()
{
  const auto overridePath = juce::SystemStats::getEnvironmentVariable("CUEDECK_TEST_VST3", {});
  if (overridePath.isNotEmpty())
    return juce::File(overridePath);

  const juce::File common(juce::SystemStats::getEnvironmentVariable("CommonProgramFiles",
                                                                    "C:\\Program Files\\Common Files"));
  for (const auto* name : { "TAL-Reverb-4.vst3", "TDR Nova.vst3", "LoudMax.vst3" })
  {
    const auto candidate = common.getChildFile("VST3").getChildFile(name);
    if (candidate.exists())
      return candidate;
  }
  return {};
}
}

// Host: a real VST3 IAudioProcessor insert on master bus PA must change that bus audio only.
int runVst3OutputChainChecks()
{
  const auto effect = findInstalledEffect();
  if (! effect.exists())
  {
    std::cout << "vst3_output_chain_skipped: nenhum VST3 de teste instalado (defina CUEDECK_TEST_VST3)\n";
    return kSkipped;
  }

  const juce::TemporaryFile fixture(".wav");
  juce::String error;
  if (! cuedeck::audio::renderSineWav(fixture.getFile(), 440.0, 2.0, 48000, error)) return 1;

  cuedeck::audio::AudioEngine engine;
  openTestPrimaryDevice(engine);
  auto project = cuedeck::persistence::ProjectStore::makeBlankProject();
  for (auto& bus : project.buses)
  {
    bus.gainDb = 0.0;
    if (bus.id == "bus.pa")
    {
      cuedeck::persistence::PluginDefinition plugin;
      plugin.id = "fx.test";
      plugin.name = effect.getFileNameWithoutExtension();
      plugin.pluginIdentifier = effect.getFullPathName();
      bus.pluginChain.plugins.push_back(plugin);
    }
  }
  engine.setBuses(project.buses);
  if (! engine.isBusPluginChainActive("bus.pa"))
  {
    std::cerr << "Cadeia de inserts VST3 (IAudioProcessor) não ficou prepared: "
              << engine.getBusPluginChainError("bus.pa") << "\n";
    return 2;
  }
  if (engine.isBusPluginChainActive("bus.palco")) return 3;

  engine.setRouting({ { "bus.pa", "dev.slot.0", "Test", { 0, 1 } },
                      { "bus.palco", "dev.slot.0", "Test", { 2, 3 } } });
  if (! engine.playFileToOutputs(fixture.getFile(), { { "bus.pa", 0.0 }, { "bus.palco", 0.0 } },
                                 "VST3", 0.0, "cue-fx", {}, error)) return 4;

  // Bus without inserts is the dry reference; difference must come from the VST3 processor.
  double difference = 0.0;
  double reference = 0.0;
  juce::AudioBuffer<float> output(4, 256);
  for (int block = 0; block < 64; ++block)
  {
    output.clear();
    renderTestBlock(engine, output);
    for (int ch = 0; ch < 2; ++ch)
      for (int i = 0; i < output.getNumSamples(); ++i)
      {
        difference += std::abs(output.getSample(ch, i) - output.getSample(ch + 2, i));
        reference += std::abs(output.getSample(ch + 2, i));
      }
  }
  if (reference < 1.0) return 5;
  if (! std::isfinite(difference) || difference / reference < 1.0e-3)
  {
    std::cerr << "O VST3 " << effect.getFileName() << " não alterou o áudio da saída PA\n";
    return 6;
  }

  std::cout << "vst3_output_chain_ok: " << effect.getFileName()
            << " (diferença relativa " << difference / reference << ")\n";
  return 0;
}

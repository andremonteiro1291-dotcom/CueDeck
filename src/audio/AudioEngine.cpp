#include "audio/AudioEngine.h"

#include <cmath>

namespace cuedeck::audio
{
AudioEngine::AudioEngine()
{
  formatManager.registerBasicFormats();
  for (auto& m : meterPeakL) m.store(0.0f);
  for (auto& m : meterPeakR) m.store(0.0f);
}

AudioEngine::~AudioEngine() { shutdown(); }

void AudioEngine::prepare(int sampleRate, int blockSize)
{
  currentSampleRate = sampleRate;
  currentBlockSize = blockSize;
  panicked.store(false);

  juce::String error = deviceManager.initialiseWithDefaultDevices(0, 2);
  if (error.isNotEmpty())
  {
    status = "falha device: " + error;
    return;
  }

  deviceManager.addAudioCallback(this);
  if (auto* d = deviceManager.getCurrentAudioDevice())
    status = d->getName() + " OK";
  else
    status = "WASAPI/default OK";
}

void AudioEngine::shutdown()
{
  deviceManager.removeAudioCallback(this);
  stopAllImmediate();
  deviceManager.closeAudioDevice();
  status = "parado";
}

void AudioEngine::setBuses(const std::vector<cuedeck::persistence::BusDefinition>& next)
{
  const juce::ScopedLock sl(lock);
  buses = next;
}

void AudioEngine::setBusGainDb(const juce::String& busId, double gainDb)
{
  const juce::ScopedLock sl(lock);
  for (auto& b : buses)
    if (b.id == busId) { b.gainDb = gainDb; return; }
}

void AudioEngine::setBusMuted(const juce::String& busId, bool muted)
{
  const juce::ScopedLock sl(lock);
  for (auto& b : buses)
    if (b.id == busId) { b.muted = muted; return; }
}

void AudioEngine::setBusSolo(const juce::String& busId, bool solo)
{
  const juce::ScopedLock sl(lock);
  for (auto& b : buses)
    if (b.id == busId) { b.solo = solo; return; }
}

double AudioEngine::getBusGainDb(const juce::String& busId) const
{
  const juce::ScopedLock sl(lock);
  for (const auto& b : buses)
    if (b.id == busId) return b.gainDb;
  return 0.0;
}

bool AudioEngine::isBusMuted(const juce::String& busId) const
{
  const juce::ScopedLock sl(lock);
  for (const auto& b : buses)
    if (b.id == busId) return b.muted;
  return false;
}

void AudioEngine::freeVoice(Voice& v)
{
  v.transport.stop();
  v.transport.setSource(nullptr);
  v.source.reset();
  v.inUse = false;
  v.paused = false;
  v.stopping = false;
  v.voiceGain = 1.0f;
  v.fadeGain = 1.0f;
  v.fadeStep = 0.0f;
  v.label = {};
  v.cueId = {};
  v.lengthSec = 0.0;
  v.targetVoiceGain.store(1.0f);
}

bool AudioEngine::playFile(const juce::File& file,
                           const juce::String& busId,
                           const juce::String& label,
                           juce::String& error)
{
  return playFile(file, busId, label, 0.0, {}, error);
}

bool AudioEngine::playFile(const juce::File& file,
                           const juce::String& busId,
                           const juce::String& label,
                           double gainDb,
                           juce::String& error)
{
  return playFile(file, busId, label, gainDb, {}, error);
}

void AudioEngine::setLiveCueGainDb(const juce::String& cueId, double gainDb)
{
  if (cueId.isEmpty())
    return;
  const float linear = (float) std::pow(10.0, gainDb / 20.0);
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.cueId == cueId)
      v.targetVoiceGain.store(linear);
}

bool AudioEngine::playFile(const juce::File& file,
                           const juce::String& busId,
                           const juce::String& label,
                           double gainDb,
                           const juce::String& cueId,
                           juce::String& error)
{
  if (panicked.load())
  {
    error = "Motor em PANIC; rearme necessário.";
    return false;
  }

  std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
  if (reader == nullptr)
  {
    error = "Não foi possível ler o ficheiro de áudio.";
    return false;
  }

  const double lengthSec = reader->lengthInSamples / juce::jmax(1.0, reader->sampleRate);
  const float voiceGainLin = (float) std::pow(10.0, gainDb / 20.0);

  const juce::ScopedLock sl(lock);
  const int idx = findFreeVoice();
  if (idx < 0)
  {
    error = "Polifonia esgotada (" + juce::String(kMaxVoices) + " vozes).";
    return false;
  }

  auto& v = voices[(size_t) idx];
  freeVoice(v);
  v.source = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
  v.transport.setSource(v.source.get(), 0, nullptr, v.source->getAudioFormatReader()->sampleRate);
  v.transport.prepareToPlay(currentBlockSize, currentSampleRate);
  v.busId = busId;
  v.label = label;
  v.cueId = cueId;
  v.lengthSec = lengthSec;
  v.inUse = true;
  v.paused = false;
  v.stopping = false;
  v.voiceGain = voiceGainLin;
  v.targetVoiceGain.store(voiceGainLin);
  v.fadeGain = 1.0f;
  v.fadeStep = 0.0f;
  v.transport.setPosition(0.0);
  v.transport.start();
  return true;
}

bool AudioEngine::applyDeviceSetup(int sampleRate,
                                   int bufferSize,
                                   const juce::String& preferredDeviceName,
                                   juce::String& error)
{
  if (preferredDeviceName.isNotEmpty())
  {
    const auto names = getAvailableDeviceNames();
    if (! names.contains(preferredDeviceName))
    {
      error = "Dispositivo de áudio «" + preferredDeviceName + "» não encontrado.";
      status = "dispositivo em falta";
      return false;
    }
  }

  auto setup = deviceManager.getAudioDeviceSetup();
  if (preferredDeviceName.isNotEmpty())
    setup.outputDeviceName = preferredDeviceName;

  setup.sampleRate = (double) juce::jmax(1, sampleRate);
  setup.bufferSize = juce::jmax(16, bufferSize);
  if (setup.outputChannels.countNumberOfSetBits() == 0)
    setup.outputChannels.setRange(0, 2, true);

  const juce::String juceError = deviceManager.setAudioDeviceSetup(setup, true);
  if (juceError.isNotEmpty())
  {
    error = "Falha ao configurar o dispositivo de áudio: " + juceError;
    status = "falha device";
    return false;
  }

  if (auto* d = deviceManager.getCurrentAudioDevice())
  {
    currentSampleRate = (int) d->getCurrentSampleRate();
    currentBlockSize = d->getCurrentBufferSizeSamples();
    status = d->getName() + " OK";
  }
  else
  {
    currentSampleRate = sampleRate;
    currentBlockSize = bufferSize;
    status = "dispositivo OK";
  }

  return true;
}

void AudioEngine::stopAllWithFade(int fadeMs)
{
  const int ms = juce::jmax(1, fadeMs);
  const juce::ScopedLock sl(lock);
  const float samples = (float) currentSampleRate * ((float) ms / 1000.0f);
  const float step = samples > 0.0f ? (-1.0f / samples) : -1.0f;
  for (auto& v : voices)
    if (v.inUse) { v.stopping = true; v.fadeStep = step; }
}

void AudioEngine::stopAllImmediate()
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices) freeVoice(v);
}

void AudioEngine::pauseAll()
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.transport.isPlaying()) { v.transport.stop(); v.paused = true; }
}

void AudioEngine::resumeAll()
{
  if (panicked.load()) return;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.paused) { v.transport.start(); v.paused = false; }
}

void AudioEngine::panic()
{
  panicked.store(true);
  stopAllImmediate();
  status = "PANIC";
}

void AudioEngine::clearPanic()
{
  panicked.store(false);
  if (auto* d = deviceManager.getCurrentAudioDevice())
    status = d->getName() + " OK";
  else
    status = "WASAPI/default OK";
}

int AudioEngine::activeVoiceCount() const
{
  const juce::ScopedLock sl(lock);
  int n = 0;
  for (const auto& v : voices) if (v.inUse) ++n;
  return n;
}

juce::String AudioEngine::deviceStatus() const { return status; }

std::vector<VoiceSnapshot> AudioEngine::getVoiceSnapshots() const
{
  const juce::ScopedLock sl(lock);
  std::vector<VoiceSnapshot> out;
  for (const auto& v : voices)
  {
    if (! v.inUse) continue;
    VoiceSnapshot s;
    s.label = v.label;
    s.busId = v.busId;
    s.lengthSec = v.lengthSec;
    s.positionSec = v.transport.getCurrentPosition();
    s.progress = v.lengthSec > 0.0 ? juce::jlimit(0.0, 1.0, s.positionSec / v.lengthSec) : 0.0;
    s.playing = v.transport.isPlaying() && ! v.paused;
    out.push_back(s);
  }
  return out;
}

std::vector<BusMeter> AudioEngine::getBusMeters() const
{
  std::vector<BusMeter> out;
  const juce::ScopedLock sl(lock);
  for (size_t i = 0; i < buses.size() && i < meterPeakL.size(); ++i)
  {
    BusMeter m;
    m.busId = buses[i].id;
    m.peakL = meterPeakL[i].load();
    m.peakR = meterPeakR[i].load();
    out.push_back(m);
  }
  return out;
}

juce::StringArray AudioEngine::getAvailableDeviceNames()
{
  juce::StringArray names;
  for (auto* t : deviceManager.getAvailableDeviceTypes())
  {
    t->scanForDevices();
    names.addArray(t->getDeviceNames(false));
  }
  names.removeDuplicates(false);
  return names;
}

int AudioEngine::findFreeVoice() const
{
  for (int i = 0; i < kMaxVoices; ++i)
    if (! voices[(size_t) i].inUse) return i;
  return -1;
}

float AudioEngine::busGainLinear(const juce::String& busId) const
{
  for (const auto& b : buses)
    if (b.id == busId)
    {
      if (! busAudible(busId)) return 0.0f;
      return (float) std::pow(10.0, b.gainDb / 20.0);
    }
  return 1.0f;
}

bool AudioEngine::busAudible(const juce::String& busId) const
{
  bool anySolo = false;
  for (const auto& b : buses) if (b.solo) anySolo = true;

  for (const auto& b : buses)
  {
    if (b.id != busId) continue;
    if (b.muted) return false;
    if (anySolo && ! b.solo) return false;
    return true;
  }
  return true;
}

void AudioEngine::decayMeters(int numSamples)
{
  const float decay = std::pow(0.5f, (float) numSamples / (float) juce::jmax(1, currentSampleRate / 4));
  for (size_t i = 0; i < meterPeakL.size(); ++i)
  {
    meterPeakL[i].store(meterPeakL[i].load() * decay);
    meterPeakR[i].store(meterPeakR[i].load() * decay);
  }
}

void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
  currentSampleRate = (int) device->getCurrentSampleRate();
  currentBlockSize = device->getCurrentBufferSizeSamples();
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    v.transport.prepareToPlay(currentBlockSize, currentSampleRate);
}

void AudioEngine::audioDeviceStopped()
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices) v.transport.releaseResources();
}

void AudioEngine::audioDeviceIOCallbackWithContext(const float* const*,
                                                  int,
                                                  float* const* outputChannelData,
                                                  int numOutputChannels,
                                                  int numSamples,
                                                  const juce::AudioIODeviceCallbackContext&)
{
  for (int ch = 0; ch < numOutputChannels; ++ch)
    if (outputChannelData[ch] != nullptr)
      juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);

  if (panicked.load())
  {
    decayMeters(numSamples);
    return;
  }

  juce::AudioBuffer<float> temp(2, numSamples);
  const juce::ScopedLock sl(lock);
  decayMeters(numSamples);

  for (auto& v : voices)
  {
    if (! v.inUse || v.paused) continue;

    temp.clear();
    juce::AudioSourceChannelInfo info(&temp, 0, numSamples);
    v.transport.getNextAudioBlock(info);

    for (int i = 0; i < numSamples; ++i)
    {
      if (v.stopping)
      {
        v.fadeGain += v.fadeStep;
        if (v.fadeGain <= 0.0f) v.fadeGain = 0.0f;
      }
      const float target = v.targetVoiceGain.load();
      const float step = 0.0008f;
      if (v.voiceGain < target)
        v.voiceGain = juce::jmin(target, v.voiceGain + step);
      else if (v.voiceGain > target)
        v.voiceGain = juce::jmax(target, v.voiceGain - step);
      const float g = v.fadeGain * v.voiceGain;
      for (int ch = 0; ch < temp.getNumChannels(); ++ch)
        temp.getWritePointer(ch)[i] *= g;
    }

    const bool knownLength = v.lengthSec > 0.05;
    const bool finished = knownLength && v.transport.hasStreamFinished();
    if (v.stopping && v.fadeGain <= 0.0f)
    {
      freeVoice(v);
      continue;
    }
    if (v.busId == "bus.preview")
    {
      if (finished)
        freeVoice(v);
      continue;
    }

    const float gain = busGainLinear(v.busId);
    const int outCh = juce::jmin(2, numOutputChannels);

    size_t busIndex = 0;
    for (size_t bi = 0; bi < buses.size(); ++bi)
      if (buses[bi].id == v.busId) { busIndex = bi; break; }

    float peakL = 0.0f, peakR = 0.0f;
    for (int ch = 0; ch < outCh; ++ch)
    {
      if (outputChannelData[ch] == nullptr) continue;
      const float* src = temp.getReadPointer(juce::jmin(ch, temp.getNumChannels() - 1));
      float* dst = outputChannelData[ch];
      for (int i = 0; i < numSamples; ++i)
      {
        const float s = src[i] * gain;
        dst[i] += s;
        if (ch == 0) peakL = juce::jmax(peakL, std::abs(s));
        else peakR = juce::jmax(peakR, std::abs(s));
      }
    }

    if (busIndex < meterPeakL.size())
    {
      meterPeakL[busIndex].store(juce::jmax(meterPeakL[busIndex].load(), peakL));
      meterPeakR[busIndex].store(juce::jmax(meterPeakR[busIndex].load(), peakR));
    }

    if (finished)
      freeVoice(v);
  }
}
}

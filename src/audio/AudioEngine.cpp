#include "audio/AudioEngine.h"

#include <cmath>

namespace cuedeck::audio
{
AudioEngine::AudioEngine()
{
  formatManager.registerBasicFormats();
}

AudioEngine::~AudioEngine()
{
  shutdown();
}

void AudioEngine::prepare(int sampleRate, int blockSize)
{
  currentSampleRate = sampleRate;
  currentBlockSize = blockSize;

  juce::String error = deviceManager.initialiseWithDefaultDevices(0, 2);
  if (error.isNotEmpty())
  {
    status = "falha device: " + error;
    return;
  }

  deviceManager.addAudioCallback(this);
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

bool AudioEngine::playFile(const juce::File& file, const juce::String& busId, juce::String& error)
{
  if (panicked.load())
  {
    error = "Motor em PANIC; rearme necessário.";
    return false;
  }

  if (busId == "bus.preview")
  {
    // Preview nunca é misturado automaticamente no PA neste motor M0:
    // a voz é marcada com busId e o callback só escreve no destino pedido.
  }

  std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
  if (reader == nullptr)
  {
    error = "Não foi possível ler o ficheiro de áudio.";
    return false;
  }

  const juce::ScopedLock sl(lock);
  const int idx = findFreeVoice();
  if (idx < 0)
  {
    error = "Polifonia esgotada (" + juce::String(kMaxVoices) + " vozes).";
    return false;
  }

  auto& v = voices[(size_t) idx];
  v.transport.stop();
  v.transport.setSource(nullptr);
  v.source = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
  v.transport.setSource(v.source.get(), 0, nullptr, v.source->getAudioFormatReader()->sampleRate);
  v.busId = busId;
  v.inUse = true;
  v.paused = false;
  v.transport.setPosition(0.0);
  v.transport.start();
  return true;
}

void AudioEngine::stopAllWithFade(int /*fadeMs*/)
{
  // M0: fade real chega em M1; por agora stop limpo.
  stopAllImmediate();
}

void AudioEngine::stopAllImmediate()
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    v.transport.stop();
    v.transport.setSource(nullptr);
    v.source.reset();
    v.inUse = false;
    v.paused = false;
  }
}

void AudioEngine::pauseAll()
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    if (v.inUse && v.transport.isPlaying())
    {
      v.transport.stop();
      v.paused = true;
    }
  }
}

void AudioEngine::resumeAll()
{
  if (panicked.load())
    return;

  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    if (v.inUse && v.paused)
    {
      v.transport.start();
      v.paused = false;
    }
  }
}

void AudioEngine::panic()
{
  panicked.store(true);
  stopAllImmediate();
  status = "PANIC";
}

int AudioEngine::activeVoiceCount() const
{
  const juce::ScopedLock sl(lock);
  int n = 0;
  for (const auto& v : voices)
    if (v.inUse)
      ++n;
  return n;
}

juce::String AudioEngine::deviceStatus() const
{
  return status;
}

int AudioEngine::findFreeVoice() const
{
  for (int i = 0; i < kMaxVoices; ++i)
    if (! voices[(size_t) i].inUse)
      return i;
  return -1;
}

float AudioEngine::busGainLinear(const juce::String& busId) const
{
  for (const auto& b : buses)
  {
    if (b.id == busId)
    {
      if (b.muted)
        return 0.0f;
      return (float) std::pow(10.0, b.gainDb / 20.0);
    }
  }
  return 1.0f;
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
  for (auto& v : voices)
    v.transport.releaseResources();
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
    return;

  juce::AudioBuffer<float> temp(2, numSamples);
  const juce::ScopedLock sl(lock);

  for (auto& v : voices)
  {
    if (! v.inUse || v.paused)
      continue;

    temp.clear();
    juce::AudioSourceChannelInfo info(&temp, 0, numSamples);
    v.transport.getNextAudioBlock(info);

    if (v.transport.hasStreamFinished())
    {
      v.transport.setSource(nullptr);
      v.source.reset();
      v.inUse = false;
      continue;
    }

    // M0: PA usa canais 0/1. Preview tem busId distinto e NÃO é somado ao PA.
    if (v.busId == "bus.preview")
      continue;

    const float gain = busGainLinear(v.busId);
    const int outCh = juce::jmin(2, numOutputChannels);
    for (int ch = 0; ch < outCh; ++ch)
    {
      if (outputChannelData[ch] == nullptr)
        continue;
      const float* src = temp.getReadPointer(juce::jmin(ch, temp.getNumChannels() - 1));
      float* dst = outputChannelData[ch];
      for (int i = 0; i < numSamples; ++i)
        dst[i] += src[i] * gain;
    }
  }
}
}

#include "audio/DeviceSlotEndpoint.h"
#include "app/Utf8.h"

#include <cstring>

namespace cuedeck::audio
{
DeviceSlotEndpoint::DeviceSlotEndpoint()
{
  fifoData.assign((size_t) kFifoFrames * 8, 0.0f);
  asrcIn.assign((size_t) kFifoFrames * 8, 0.0f);
  asrcOut.assign((size_t) kFifoFrames * 8, 0.0f);
  asrc.configure(kFifoFrames, 2);
  setStatus(cuedeck::u8s(u8"Slot fechado."));
}

DeviceSlotEndpoint::~DeviceSlotEndpoint()
{
  close();
}

void DeviceSlotEndpoint::setStatus(const juce::String& text)
{
  const juce::ScopedLock sl(statusLock);
  statusText = text;
}

juce::String DeviceSlotEndpoint::status() const
{
  const juce::ScopedLock sl(statusLock);
  return statusText;
}

juce::StringArray DeviceSlotEndpoint::outputChannelNames() const
{
  if (auto* device = manager.getCurrentAudioDevice())
    return device->getOutputChannelNames();
  return {};
}

void DeviceSlotEndpoint::close()
{
  feedFlag.store(false, std::memory_order_release);
  openFlag.store(false, std::memory_order_release);
  manager.removeAudioCallback(this);
  {
    const juce::ScopedLock sl(fifoLock);
    fifo.reset();
  }
  manager.closeAudioDevice();
  overflowCount.store(0, std::memory_order_relaxed);
  underflowCount.store(0, std::memory_order_relaxed);
  asrc.resetCounters();
  openedName.clear();
  setStatus(cuedeck::u8s(u8"Slot fechado."));
}

bool DeviceSlotEndpoint::open(const juce::String& deviceName,
                              int sampleRate,
                              int bufferSize,
                              int channelCount,
                              juce::String& error)
{
  close();
  if (deviceName.isEmpty())
  {
    error = cuedeck::u8s(u8"Nome do dispositivo em falta. Slot em silêncio.");
    setStatus(error);
    return false;
  }

  juce::StringArray names;
  for (auto* t : manager.getAvailableDeviceTypes())
  {
    t->scanForDevices();
    names.addArray(t->getDeviceNames(false));
  }
  names.removeDuplicates(false);
  if (! names.contains(deviceName))
  {
    error = cuedeck::u8s(u8"Dispositivo «") + deviceName
            + cuedeck::u8s(u8"» não encontrado. Slot em silêncio.");
    setStatus(error);
    return false;
  }

  channels = juce::jlimit(1, 32, channelCount > 0 ? channelCount : 2);
  fifoData.assign((size_t) kFifoFrames * (size_t) channels, 0.0f);
  asrcIn.assign((size_t) kFifoFrames * (size_t) channels, 0.0f);
  asrcOut.assign((size_t) kFifoFrames * (size_t) channels, 0.0f);

  juce::AudioDeviceManager::AudioDeviceSetup setup;
  setup.outputDeviceName = deviceName;
  setup.inputDeviceName.clear();
  setup.sampleRate = (double) juce::jmax(1, sampleRate);
  setup.bufferSize = juce::jmax(16, bufferSize);
  setup.useDefaultInputChannels = false;
  setup.useDefaultOutputChannels = false;
  setup.inputChannels.clear();
  setup.outputChannels.setRange(0, channels, true);

  const juce::String juceError = manager.initialise(0, channels, nullptr, false, deviceName, &setup);
  auto* device = manager.getCurrentAudioDevice();
  if (juceError.isNotEmpty() || device == nullptr || device->getName() != deviceName)
  {
    manager.removeAudioCallback(this);
    manager.closeAudioDevice();
    error = juceError.isNotEmpty()
              ? cuedeck::u8s(u8"Não foi possível abrir o slot: ") + juceError
              : cuedeck::u8s(u8"O slot não abriu «") + deviceName + cuedeck::u8s(u8"». Silêncio.");
    setStatus(error);
    return false;
  }

  const int openedChannels = device->getOutputChannelNames().size();
  channels = juce::jlimit(1, juce::jmax(1, openedChannels), channels);
  fifoData.assign((size_t) kFifoFrames * (size_t) channels, 0.0f);

  {
    const juce::ScopedLock sl(fifoLock);
    fifo.reset();
  }
  overflowCount.store(0, std::memory_order_relaxed);
  underflowCount.store(0, std::memory_order_relaxed);
  asrc.resetCounters();
  asrc.configure(kFifoFrames, 2);
  openedName = device->getName();
  manager.addAudioCallback(this);
  openFlag.store(true, std::memory_order_release);
  feedFlag.store(true, std::memory_order_release);

  const int openedRate = (int) device->getCurrentSampleRate();
  juce::String note = openedName + " @ " + juce::String(openedRate) + cuedeck::u8s(u8" Hz · ")
                      + juce::String(channels) + cuedeck::u8s(u8" ch. Satélite (FIFO/ASRC); sem sync à amostra.");
  if (openedRate != sampleRate)
    note += cuedeck::u8s(u8" Taxa pedida ") + juce::String(sampleRate)
            + cuedeck::u8s(u8" Hz ≠ aberta ") + juce::String(openedRate) + " Hz.";
  setStatus(note);
  return true;
}

void DeviceSlotEndpoint::pushInterleaved(const float* interleaved, int numFrames) noexcept
{
  if (! feedFlag.load(std::memory_order_acquire) || interleaved == nullptr || numFrames <= 0 || channels <= 0)
    return;

  const juce::ScopedLock sl(fifoLock);
  int written = 0;
  while (written < numFrames)
  {
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    fifo.prepareToWrite(numFrames - written, start1, size1, start2, size2);
    if (size1 + size2 <= 0)
    {
      overflowCount.fetch_add((std::uint64_t) (numFrames - written), std::memory_order_relaxed);
      break;
    }
    auto copyBlock = [&](int start, int size)
    {
      for (int i = 0; i < size; ++i)
        for (int ch = 0; ch < channels; ++ch)
          fifoData[(size_t) (start + i) * (size_t) channels + (size_t) ch]
            = interleaved[((size_t) written + (size_t) i) * (size_t) channels + (size_t) ch];
    };
    copyBlock(start1, size1);
    written += size1;
    copyBlock(start2, size2);
    written += size2;
    fifo.finishedWrite(size1 + size2);
  }
}

void DeviceSlotEndpoint::renderOutput(float* const* outputChannelData, int numOutputChannels, int numSamples) noexcept
{
  if (outputChannelData == nullptr || numSamples <= 0 || channels <= 0)
    return;

  for (int ch = 0; ch < numOutputChannels; ++ch)
    if (outputChannelData[ch] != nullptr)
      juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);

  if (! feedFlag.load(std::memory_order_acquire))
    return;

  const juce::ScopedLock sl(fifoLock);
  const int ready = fifo.getNumReady();
  const int correction = asrc.recommendCorrection(ready, numSamples);
  // correction < 0 → consumir mais (drenar). correction > 0 → consumir menos.
  int framesToRead = numSamples - correction;
  framesToRead = juce::jlimit(1, juce::jmin(ready, (int) asrcIn.size() / juce::jmax(1, channels)), framesToRead);

  if (fifo.getNumReady() < framesToRead)
  {
    underflowCount.fetch_add(1, std::memory_order_relaxed);
    const int stale = fifo.getNumReady();
    if (stale > 0)
    {
      int s1 = 0, sz1 = 0, s2 = 0, sz2 = 0;
      fifo.prepareToRead(stale, s1, sz1, s2, sz2);
      fifo.finishedRead(sz1 + sz2);
    }
    return;
  }

  int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
  fifo.prepareToRead(framesToRead, start1, size1, start2, size2);
  int filled = 0;
  auto copyRange = [&](int frameIndex, int frameCount)
  {
    if (frameCount <= 0)
      return;
    std::memcpy(asrcIn.data() + (size_t) filled * (size_t) channels,
                fifoData.data() + (size_t) frameIndex * (size_t) channels,
                sizeof(float) * (size_t) frameCount * (size_t) channels);
    filled += frameCount;
  };
  copyRange(start1, size1);
  copyRange(start2, size2);
  fifo.finishedRead(size1 + size2);

  if (filled <= 0)
    return;

  if ((int) asrcOut.size() < numSamples * channels)
    return;

  if (! resampleLinearInterleaved(asrcIn.data(), filled, asrcOut.data(), numSamples, channels))
    return;

  for (int i = 0; i < numSamples; ++i)
    for (int ch = 0; ch < channels && ch < numOutputChannels; ++ch)
      if (outputChannelData[ch] != nullptr)
        outputChannelData[ch][i] = asrcOut[(size_t) i * (size_t) channels + (size_t) ch];
}

void DeviceSlotEndpoint::audioDeviceIOCallbackWithContext(const float* const*,
                                                         int,
                                                         float* const* outputChannelData,
                                                         int numOutputChannels,
                                                         int numSamples,
                                                         const juce::AudioIODeviceCallbackContext&)
{
  renderOutput(outputChannelData, numOutputChannels, numSamples);
}

void DeviceSlotEndpoint::audioDeviceStopped()
{
  feedFlag.store(false, std::memory_order_release);
  openFlag.store(false, std::memory_order_release);
  setStatus(cuedeck::u8s(u8"Dispositivo do slot parou. Sem fallback."));
}
}

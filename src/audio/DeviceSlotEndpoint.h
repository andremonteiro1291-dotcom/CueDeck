#pragma once

#include <juce_audio_devices/juce_audio_devices.h>

#include "audio/AsrcLinearResampler.h"
#include "audio/AsrcOccupancyController.h"

#include <atomic>
#include <cstdint>
#include <vector>

namespace cuedeck::audio
{
/** Host satellite audio device endpoint (physical output channels).
    Not a VST3 IComponent bus — pulls interleaved frames from a FIFO in the device
    callback (never re-renders cues). No sample-accurate sync with the master clock. */
class DeviceSlotEndpoint final : public juce::AudioIODeviceCallback
{
public:
  static constexpr int kFifoFrames = 8192;

  DeviceSlotEndpoint();
  ~DeviceSlotEndpoint() override;

  DeviceSlotEndpoint(const DeviceSlotEndpoint&) = delete;
  DeviceSlotEndpoint& operator=(const DeviceSlotEndpoint&) = delete;

  bool open(const juce::String& deviceName,
            int sampleRate,
            int bufferSize,
            int channelCount,
            juce::String& error);
  void close();

  bool isOpen() const noexcept { return openFlag.load(std::memory_order_acquire); }
  juce::String status() const;
  juce::String deviceName() const { return openedName; }
  int channelCount() const noexcept { return channels; }
  juce::StringArray outputChannelNames() const;

  /** Empurrar frames interleaved (numFrames * channels) a partir do callback mestre. */
  void pushInterleaved(const float* interleaved, int numFrames) noexcept;

  std::uint64_t overflowFrames() const noexcept
  {
    return overflowCount.load(std::memory_order_relaxed);
  }
  std::uint64_t underflowBlocks() const noexcept
  {
    return underflowCount.load(std::memory_order_relaxed);
  }

  void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                        int numInputChannels,
                                        float* const* outputChannelData,
                                        int numOutputChannels,
                                        int numSamples,
                                        const juce::AudioIODeviceCallbackContext& context) override;
  void audioDeviceAboutToStart(juce::AudioIODevice*) override {}
  void audioDeviceStopped() override;

private:
  void setStatus(const juce::String& text);
  void renderOutput(float* const* outputChannelData, int numOutputChannels, int numSamples) noexcept;

  juce::AudioDeviceManager manager;
  juce::AbstractFifo fifo { kFifoFrames };
  std::vector<float> fifoData;
  std::vector<float> asrcIn;
  std::vector<float> asrcOut;
  AsrcOccupancyController asrc;
  mutable juce::CriticalSection statusLock;
  juce::String statusText;
  juce::String openedName;
  int channels = 2;
  std::atomic<bool> openFlag { false };
  std::atomic<bool> feedFlag { false };
  std::atomic<std::uint64_t> overflowCount { 0 };
  std::atomic<std::uint64_t> underflowCount { 0 };
  juce::CriticalSection fifoLock;
};
}

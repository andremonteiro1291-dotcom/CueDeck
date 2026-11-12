#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "persistence/ProjectStore.h"

#include <array>
#include <atomic>

namespace cuedeck::audio
{
class AudioEngine final : private juce::AudioIODeviceCallback
{
public:
  static constexpr int kMaxVoices = 16;

  AudioEngine();
  ~AudioEngine() override;

  void prepare(int sampleRate, int blockSize);
  void shutdown();
  void setBuses(const std::vector<cuedeck::persistence::BusDefinition>& buses);
  void setBusGainDb(const juce::String& busId, double gainDb);
  double getBusGainDb(const juce::String& busId) const;

  bool playFile(const juce::File& file, const juce::String& busId, juce::String& error);
  void stopAllWithFade(int fadeMs);
  void stopAllImmediate();
  void pauseAll();
  void resumeAll();
  void panic();
  void clearPanic();

  int activeVoiceCount() const;
  int maxVoices() const noexcept { return kMaxVoices; }
  juce::String deviceStatus() const;
  bool isPanicked() const noexcept { return panicked.load(); }

private:
  struct Voice
  {
    std::unique_ptr<juce::AudioFormatReaderSource> source;
    juce::AudioTransportSource transport;
    juce::String busId;
    bool inUse = false;
    bool paused = false;
    float fadeGain = 1.0f;
    float fadeStep = 0.0f; // por amostra; <0 a fade-out
    bool stopping = false;
  };

  void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                        int numInputChannels,
                                        float* const* outputChannelData,
                                        int numOutputChannels,
                                        int numSamples,
                                        const juce::AudioIODeviceCallbackContext& context) override;
  void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
  void audioDeviceStopped() override;

  int findFreeVoice() const;
  float busGainLinear(const juce::String& busId) const;
  void freeVoice(Voice& v);

  juce::AudioDeviceManager deviceManager;
  juce::AudioFormatManager formatManager;
  std::array<Voice, kMaxVoices> voices {};
  std::vector<cuedeck::persistence::BusDefinition> buses;
  mutable juce::CriticalSection lock;
  std::atomic<bool> panicked { false };
  int currentSampleRate = 48000;
  int currentBlockSize = 256;
  juce::String status { "inicializando" };
};
}

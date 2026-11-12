#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "persistence/ProjectStore.h"

#include <array>
#include <atomic>
#include <vector>

namespace cuedeck::audio
{
struct VoiceSnapshot
{
  juce::String label;
  juce::String busId;
  double progress = 0.0; // 0..1
  double positionSec = 0.0;
  double lengthSec = 0.0;
  bool playing = false;
};

struct BusMeter
{
  juce::String busId;
  float peakL = 0.0f;
  float peakR = 0.0f;
};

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
  void setBusMuted(const juce::String& busId, bool muted);
  void setBusSolo(const juce::String& busId, bool solo);
  double getBusGainDb(const juce::String& busId) const;
  bool isBusMuted(const juce::String& busId) const;

  bool playFile(const juce::File& file,
                const juce::String& busId,
                const juce::String& label,
                juce::String& error);
  bool playFile(const juce::File& file,
                const juce::String& busId,
                const juce::String& label,
                double gainDb,
                juce::String& error);
  bool playFile(const juce::File& file,
                const juce::String& busId,
                const juce::String& label,
                double gainDb,
                const juce::String& cueId,
                juce::String& error);

  /** Altera o ganho de uma cue que já está a tocar, sem a reiniciar. */
  void setLiveCueGainDb(const juce::String& cueId, double gainDb);
  bool applyDeviceSetup(int sampleRate,
                        int bufferSize,
                        const juce::String& preferredDeviceName,
                        juce::String& error);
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
  int sampleRate() const noexcept { return currentSampleRate; }
  int bufferSize() const noexcept { return currentBlockSize; }

  std::vector<VoiceSnapshot> getVoiceSnapshots() const;
  std::vector<BusMeter> getBusMeters() const;
  juce::StringArray getAvailableDeviceNames();

  juce::AudioDeviceManager& getDeviceManager() noexcept { return deviceManager; }

private:
  struct Voice
  {
    std::unique_ptr<juce::AudioFormatReaderSource> source;
    juce::AudioTransportSource transport;
    juce::String busId;
    juce::String label;
    juce::String cueId;
    double lengthSec = 0.0;
    bool inUse = false;
    bool paused = false;
    float voiceGain = 1.0f;
    std::atomic<float> targetVoiceGain { 1.0f };
    float fadeGain = 1.0f;
    float fadeStep = 0.0f;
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
  bool busAudible(const juce::String& busId) const;
  void freeVoice(Voice& v);
  void decayMeters(int numSamples);

  juce::AudioDeviceManager deviceManager;
  juce::AudioFormatManager formatManager;
  std::array<Voice, kMaxVoices> voices {};
  std::vector<cuedeck::persistence::BusDefinition> buses;
  mutable juce::CriticalSection lock;
  std::atomic<bool> panicked { false };
  int currentSampleRate = 48000;
  int currentBlockSize = 256;
  juce::String status { "inicializando" };

  std::array<std::atomic<float>, 8> meterPeakL {};
  std::array<std::atomic<float>, 8> meterPeakR {};
};
}

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cuedeck::audio
{
enum class TestToneKind
{
  Sine,
  Pink,
  White,
  /** Ciclo: voz QDeck en-US («left»/«right») + 2 s rosa L→R → loop (todas as línguas). */
  Soundcheck
};

enum class TestToneChannelMask
{
  Both = 0,
  Left = 1,
  Right = 2
};

/** Gerador de tom de teste (Ensaio). Cada kind toca em loop até setEnabled(false). */
class TestToneGenerator
{
public:
  void prepare(double sampleRate, int maxBlock) noexcept;
  /** Carrega WAVs L/R em inglês (left/right) — idioma da UI ignorado. Message thread. */
  void loadSoundcheckAssets(const juce::String& languageCode = "en-US");

  void setKind(TestToneKind kind) noexcept;
  TestToneKind kind() const noexcept { return kind_; }
  void setEnabled(bool on) noexcept;
  bool isEnabled() const noexcept { return enabled_.load(std::memory_order_relaxed); }
  void setFrequencyHz(double hz) noexcept
  {
    frequencyHz_.store(juce::jlimit(20.0, 20000.0, hz), std::memory_order_relaxed);
  }
  double frequencyHz() const noexcept { return frequencyHz_.load(std::memory_order_relaxed); }
  void setGainDb(double db) noexcept { targetGainLin_ = (float) std::pow(10.0, db / 20.0); }
  void setChannelMask(TestToneChannelMask mask) noexcept { channelMask_ = mask; }
  TestToneChannelMask channelMask() const noexcept { return channelMask_; }

  juce::String statusLabel() const;
  void process(juce::AudioBuffer<float>& buffer) noexcept;

private:
  enum class SoundcheckPhase
  {
    VoiceL,
    PinkL,
    VoiceR,
    PinkR
  };

  float nextNoiseSample(bool pink) noexcept;
  void writeSample(juce::AudioBuffer<float>& buffer, int i, float s,
                   TestToneChannelMask mask) noexcept;
  void resetSoundcheck() noexcept;
  void advanceSoundcheckPhase() noexcept;

  TestToneKind kind_ = TestToneKind::Sine;
  TestToneChannelMask channelMask_ = TestToneChannelMask::Both;
  std::atomic<bool> enabled_ { false };
  double sampleRate_ = 48000.0;
  double phase_ = 0.0;
  std::atomic<double> frequencyHz_ { 1000.0 };
  float targetGainLin_ = 0.1f;
  float currentGainLin_ = 0.0f;
  float rampStep_ = 0.0f;
  std::uint32_t pinkRows_[16] {};
  std::uint32_t pinkRunning_ = 0;
  int pinkIndex_ = 0;

  SoundcheckPhase soundcheckPhase_ = SoundcheckPhase::VoiceL;
  double voicePos_ = 0.0;
  int pinkSamplesLeft_ = 0;

  std::vector<float> messageL_;
  std::vector<float> messageR_;
  double messageSampleRate_ = 48000.0;
  static constexpr double kPinkSeconds = 2.0;
};
}

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <cmath>
#include <cstdint>

namespace cuedeck::audio
{
enum class TestToneKind
{
  Sine,
  Pink
};

/** Máscara de canais no master: L, R ou ambos. */
enum class TestToneChannelMask
{
  Both = 0,
  Left = 1,
  Right = 2
};

/** Gerador de tom de teste (sine / pink). Destinado a Ensaio — UI deve bloquear em Espetáculo. */
class TestToneGenerator
{
public:
  void prepare(double sampleRate, int maxBlock) noexcept;
  void setKind(TestToneKind kind) noexcept { kind_ = kind; }
  TestToneKind kind() const noexcept { return kind_; }
  void setEnabled(bool on) noexcept;
  bool isEnabled() const noexcept { return enabled_.load(std::memory_order_relaxed); }
  void setFrequencyHz(double hz) noexcept { frequencyHz_ = juce::jlimit(20.0, 12000.0, hz); }
  void setGainDb(double db) noexcept { targetGainLin_ = (float) std::pow(10.0, db / 20.0); }
  void setChannelMask(TestToneChannelMask mask) noexcept { channelMask_ = mask; }
  TestToneChannelMask channelMask() const noexcept { return channelMask_; }

  /** Preenche buffer estéreo (ou mono) — seguro no callback. */
  void process(juce::AudioBuffer<float>& buffer) noexcept;

private:
  TestToneKind kind_ = TestToneKind::Sine;
  TestToneChannelMask channelMask_ = TestToneChannelMask::Both;
  std::atomic<bool> enabled_ { false };
  double sampleRate_ = 48000.0;
  double phase_ = 0.0;
  double frequencyHz_ = 1000.0;
  float targetGainLin_ = 0.1f;
  float currentGainLin_ = 0.0f;
  float rampStep_ = 0.0f;
  std::uint32_t pinkRows_[16] {};
  std::uint32_t pinkRunning_ = 0;
  int pinkIndex_ = 0;
};
}

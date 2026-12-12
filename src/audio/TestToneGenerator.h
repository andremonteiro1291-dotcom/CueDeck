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

/** Gerador de tom de teste (sine / pink). Destinado a Ensaio — UI deve bloquear em Espetáculo. */
class TestToneGenerator
{
public:
  void prepare(double sampleRate, int maxBlock) noexcept;
  void setKind(TestToneKind kind) noexcept { kind_ = kind; }
  TestToneKind kind() const noexcept { return kind_; }
  void setEnabled(bool on) noexcept { enabled_.store(on, std::memory_order_relaxed); }
  bool isEnabled() const noexcept { return enabled_.load(std::memory_order_relaxed); }
  void setFrequencyHz(double hz) noexcept { frequencyHz_ = juce::jlimit(20.0, 12000.0, hz); }
  void setGainDb(double db) noexcept { gainLin_ = (float) std::pow(10.0, db / 20.0); }

  /** Preenche buffer estéreo (ou mono) — seguro no callback. */
  void process(juce::AudioBuffer<float>& buffer) noexcept;

private:
  TestToneKind kind_ = TestToneKind::Sine;
  std::atomic<bool> enabled_ { false };
  double sampleRate_ = 48000.0;
  double phase_ = 0.0;
  double frequencyHz_ = 1000.0;
  float gainLin_ = 0.1f;
  std::uint32_t pinkRows_[16] {};
  std::uint32_t pinkRunning_ = 0;
  int pinkIndex_ = 0;
};
}

#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cmath>
#include <vector>

namespace cuedeck::audio
{
/** Medição LUFS aproximada (K-weight) + True Peak ×2 — thread de áudio, sem alocações no process. */
class LiveLoudnessMeter
{
public:
  void prepare(double sampleRate) noexcept;
  void resetIntegrated() noexcept;
  void resetHolds() noexcept;
  void resetAll() noexcept;

  /** Consome um bloco estéreo (ou mono duplicado). */
  void process(const float* left, const float* right, int numSamples) noexcept;

  float momentaryLufs() const noexcept { return momentaryLufs_; }
  float shortTermLufs() const noexcept { return shortTermLufs_; }
  float integratedLufs() const noexcept { return integratedLufs_; }
  float truePeakDb() const noexcept { return truePeakDb_; }
  float truePeakHoldDb() const noexcept { return truePeakHoldDb_; }
  float peakHoldLDb() const noexcept { return peakHoldLDb_; }
  float peakHoldRDb() const noexcept { return peakHoldRDb_; }

private:
  void pushMomentary(double meanSq) noexcept;
  void pushShort(double meanSq) noexcept;

  double sampleRate_ = 48000.0;
  // K-weight biquad state (L/R × 2 stages).
  std::array<double, 8> kwState_ {};
  double blockEnergy_ = 0.0;
  int blockSamples_ = 0;
  int blockTarget_ = 480; // ~10 ms

  static constexpr int kMomBins = 40;   // 400 ms / 10 ms
  static constexpr int kShortBins = 300; // 3 s / 10 ms
  std::array<double, kMomBins> momRing_ {};
  std::array<double, kShortBins> shortRing_ {};
  int momIdx_ = 0;
  int shortIdx_ = 0;
  int momFilled_ = 0;
  int shortFilled_ = 0;

  // Integrated: gated blocks (~400 ms).
  double integSum_ = 0.0;
  int integCount_ = 0;
  double integBlockEnergy_ = 0.0;
  int integBlockSamples_ = 0;
  int integBlockTarget_ = 19200; // 400 ms @ 48k

  float momentaryLufs_ = -70.0f;
  float shortTermLufs_ = -70.0f;
  float integratedLufs_ = -70.0f;
  float truePeakDb_ = -70.0f;
  float truePeakHoldDb_ = -70.0f;
  float peakHoldLDb_ = -70.0f;
  float peakHoldRDb_ = -70.0f;
  float lastL_ = 0.0f;
  float lastR_ = 0.0f;
};

/** Tecto suave pós-fader (brickwall aproximado). */
inline float softLimitSample(float x, float ceilingLin) noexcept
{
  const float c = juce::jmax(1.0e-6f, ceilingLin);
  if (std::abs(x) <= c)
    return x;
  return std::copysign(c, x);
}
}

#include "audio/LiveLoudnessMeter.h"

namespace cuedeck::audio
{
namespace
{
constexpr double kSilence = 1.0e-12;

double meanToLufs(double meanSq) noexcept
{
  if (meanSq < kSilence)
    return -70.0;
  return -0.691 + 10.0 * std::log10(meanSq);
}

float linToDb(float lin) noexcept
{
  if (lin < 1.0e-9f)
    return -70.0f;
  return juce::Decibels::gainToDecibels(lin, -70.0f);
}

// K-weight stage 1 (shelf) + stage 2 (highpass) — coeficientes a 48 kHz, reescalados grosseiramente.
void applyKw(double& x, double& z1, double& z2, double b0, double b1, double b2, double a1, double a2) noexcept
{
  const double y = b0 * x + z1;
  z1 = b1 * x - a1 * y + z2;
  z2 = b2 * x - a2 * y;
  x = y;
}
}

void LiveLoudnessMeter::prepare(double sampleRate) noexcept
{
  sampleRate_ = juce::jmax(1.0, sampleRate);
  blockTarget_ = juce::jmax(1, (int) std::lround(sampleRate_ * 0.010));
  integBlockTarget_ = juce::jmax(1, (int) std::lround(sampleRate_ * 0.400));
  resetAll();
}

void LiveLoudnessMeter::resetIntegrated() noexcept
{
  integSum_ = 0.0;
  integCount_ = 0;
  integBlockEnergy_ = 0.0;
  integBlockSamples_ = 0;
  integratedLufs_ = -70.0f;
}

void LiveLoudnessMeter::resetHolds() noexcept
{
  truePeakHoldDb_ = -70.0f;
  peakHoldLDb_ = -70.0f;
  peakHoldRDb_ = -70.0f;
}

void LiveLoudnessMeter::resetAll() noexcept
{
  kwState_.fill(0.0);
  blockEnergy_ = 0.0;
  blockSamples_ = 0;
  momRing_.fill(0.0);
  shortRing_.fill(0.0);
  momIdx_ = shortIdx_ = 0;
  momFilled_ = shortFilled_ = 0;
  lastL_ = lastR_ = 0.0f;
  momentaryLufs_ = shortTermLufs_ = -70.0f;
  truePeakDb_ = -70.0f;
  resetIntegrated();
  resetHolds();
}

void LiveLoudnessMeter::pushMomentary(double meanSq) noexcept
{
  momRing_[(size_t) momIdx_] = meanSq;
  momIdx_ = (momIdx_ + 1) % kMomBins;
  momFilled_ = juce::jmin(kMomBins, momFilled_ + 1);
  double sum = 0.0;
  for (int i = 0; i < momFilled_; ++i)
    sum += momRing_[(size_t) i];
  momentaryLufs_ = (float) meanToLufs(sum / (double) juce::jmax(1, momFilled_));
}

void LiveLoudnessMeter::pushShort(double meanSq) noexcept
{
  shortRing_[(size_t) shortIdx_] = meanSq;
  shortIdx_ = (shortIdx_ + 1) % kShortBins;
  shortFilled_ = juce::jmin(kShortBins, shortFilled_ + 1);
  double sum = 0.0;
  const int n = shortFilled_;
  for (int i = 0; i < n; ++i)
    sum += shortRing_[(size_t) i];
  shortTermLufs_ = (float) meanToLufs(sum / (double) juce::jmax(1, n));
}

void LiveLoudnessMeter::process(const float* left, const float* right, int numSamples) noexcept
{
  if (left == nullptr || numSamples <= 0)
    return;
  if (right == nullptr)
    right = left;

  // Coefs K-weight @48k (ITU approx); ok para UI live.
  constexpr double hs_b0 = 1.53512485958697, hs_b1 = -2.69169618940638, hs_b2 = 1.19839281085285;
  constexpr double hs_a1 = -1.690660079570826, hs_a2 = 0.73248077421585;
  constexpr double hp_b0 = 1.0, hp_b1 = -2.0, hp_b2 = 1.0;
  constexpr double hp_a1 = -1.99004745483398, hp_a2 = 0.99007225036621;

  float peakL = 0.0f, peakR = 0.0f, tp = 0.0f;

  for (int i = 0; i < numSamples; ++i)
  {
    float l = left[i];
    float r = right[i];
    peakL = juce::jmax(peakL, std::abs(l));
    peakR = juce::jmax(peakR, std::abs(r));

    // True-peak ×2 linear.
    const float midL = 0.5f * (lastL_ + l);
    const float midR = 0.5f * (lastR_ + r);
    tp = juce::jmax(tp, juce::jmax(std::abs(l), juce::jmax(std::abs(r), juce::jmax(std::abs(midL), std::abs(midR)))));
    lastL_ = l;
    lastR_ = r;

    double xl = (double) l;
    double xr = (double) r;
    applyKw(xl, kwState_[0], kwState_[1], hs_b0, hs_b1, hs_b2, hs_a1, hs_a2);
    applyKw(xl, kwState_[2], kwState_[3], hp_b0, hp_b1, hp_b2, hp_a1, hp_a2);
    applyKw(xr, kwState_[4], kwState_[5], hs_b0, hs_b1, hs_b2, hs_a1, hs_a2);
    applyKw(xr, kwState_[6], kwState_[7], hp_b0, hp_b1, hp_b2, hp_a1, hp_a2);

    const double e = 0.5 * (xl * xl + xr * xr);
    blockEnergy_ += e;
    ++blockSamples_;
    if (blockSamples_ >= blockTarget_)
    {
      const double mean = blockEnergy_ / (double) blockSamples_;
      pushMomentary(mean);
      pushShort(mean);
      blockEnergy_ = 0.0;
      blockSamples_ = 0;
    }

    integBlockEnergy_ += e;
    ++integBlockSamples_;
    if (integBlockSamples_ >= integBlockTarget_)
    {
      const double mean = integBlockEnergy_ / (double) integBlockSamples_;
      // Gate absoluto ≈ −70 LUFS.
      if (meanToLufs(mean) > -70.0)
      {
        integSum_ += mean;
        ++integCount_;
        integratedLufs_ = (float) meanToLufs(integSum_ / (double) juce::jmax(1, integCount_));
      }
      integBlockEnergy_ = 0.0;
      integBlockSamples_ = 0;
    }
  }

  truePeakDb_ = linToDb(tp);
  truePeakHoldDb_ = juce::jmax(truePeakHoldDb_, truePeakDb_);
  peakHoldLDb_ = juce::jmax(peakHoldLDb_, linToDb(peakL));
  peakHoldRDb_ = juce::jmax(peakHoldRDb_, linToDb(peakR));
}
}

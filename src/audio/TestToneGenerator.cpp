#include "audio/TestToneGenerator.h"

#include <cmath>

namespace cuedeck::audio
{
void TestToneGenerator::prepare(double sampleRate, int /*maxBlock*/) noexcept
{
  sampleRate_ = juce::jmax(1.0, sampleRate);
  phase_ = 0.0;
  // ~5 ms ramp.
  rampStep_ = (float) (1.0 / juce::jmax(1.0, sampleRate_ * 0.005));
  currentGainLin_ = enabled_.load(std::memory_order_relaxed) ? targetGainLin_ : 0.0f;
  for (auto& r : pinkRows_)
    r = 0;
  pinkRunning_ = 0;
  pinkIndex_ = 0;
}

void TestToneGenerator::setEnabled(bool on) noexcept
{
  enabled_.store(on, std::memory_order_relaxed);
  if (! on)
  {
    // Ramp handled in process toward 0; keep target.
  }
  else
  {
    // Começa em silêncio e sobe até ao ganho pedido.
    currentGainLin_ = 0.0f;
  }
}

void TestToneGenerator::process(juce::AudioBuffer<float>& buffer) noexcept
{
  const int n = buffer.getNumSamples();
  const int chans = buffer.getNumChannels();
  if (n <= 0 || chans <= 0)
    return;

  const bool wantOn = enabled_.load(std::memory_order_relaxed);
  const float target = wantOn ? targetGainLin_ : 0.0f;

  if (kind_ == TestToneKind::Sine)
  {
    const double inc = juce::MathConstants<double>::twoPi * frequencyHz_ / sampleRate_;
    for (int i = 0; i < n; ++i)
    {
      if (currentGainLin_ < target)
        currentGainLin_ = juce::jmin(target, currentGainLin_ + rampStep_ * targetGainLin_);
      else if (currentGainLin_ > target)
        currentGainLin_ = juce::jmax(target, currentGainLin_ - rampStep_ * juce::jmax(targetGainLin_, 0.01f));

      const float s = (float) (std::sin(phase_) * (double) currentGainLin_);
      phase_ += inc;
      if (phase_ > juce::MathConstants<double>::twoPi)
        phase_ -= juce::MathConstants<double>::twoPi;
      for (int ch = 0; ch < chans; ++ch)
      {
        if (channelMask_ == TestToneChannelMask::Left && ch != 0)
          continue;
        if (channelMask_ == TestToneChannelMask::Right && ch != 1)
          continue;
        buffer.addSample(ch, i, s);
      }
    }
    return;
  }

  for (int i = 0; i < n; ++i)
  {
    if (currentGainLin_ < target)
      currentGainLin_ = juce::jmin(target, currentGainLin_ + rampStep_ * targetGainLin_);
    else if (currentGainLin_ > target)
      currentGainLin_ = juce::jmax(target, currentGainLin_ - rampStep_ * juce::jmax(targetGainLin_, 0.01f));

    pinkIndex_ = (pinkIndex_ + 1) & 15;
    const std::uint32_t white = (std::uint32_t) (juce::Random::getSystemRandom().nextInt());
    pinkRunning_ -= pinkRows_[pinkIndex_];
    pinkRows_[pinkIndex_] = white;
    pinkRunning_ += white;
    const float s = ((float) ((int) (pinkRunning_ >> 16)) / 32768.0f) * currentGainLin_ * 0.25f;
    for (int ch = 0; ch < chans; ++ch)
    {
      if (channelMask_ == TestToneChannelMask::Left && ch != 0)
        continue;
      if (channelMask_ == TestToneChannelMask::Right && ch != 1)
        continue;
      buffer.addSample(ch, i, s);
    }
  }
}
}

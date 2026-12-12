#include "audio/TestToneGenerator.h"

#include <cmath>

namespace cuedeck::audio
{
void TestToneGenerator::prepare(double sampleRate, int /*maxBlock*/) noexcept
{
  sampleRate_ = juce::jmax(1.0, sampleRate);
  phase_ = 0.0;
  for (auto& r : pinkRows_)
    r = 0;
  pinkRunning_ = 0;
  pinkIndex_ = 0;
}

void TestToneGenerator::process(juce::AudioBuffer<float>& buffer) noexcept
{
  if (! enabled_.load(std::memory_order_relaxed) || buffer.getNumSamples() <= 0)
    return;

  const int n = buffer.getNumSamples();
  const int chans = buffer.getNumChannels();
  if (kind_ == TestToneKind::Sine)
  {
    const double inc = juce::MathConstants<double>::twoPi * frequencyHz_ / sampleRate_;
    for (int i = 0; i < n; ++i)
    {
      const float s = (float) (std::sin(phase_) * (double) gainLin_);
      phase_ += inc;
      if (phase_ > juce::MathConstants<double>::twoPi)
        phase_ -= juce::MathConstants<double>::twoPi;
      for (int ch = 0; ch < chans; ++ch)
        buffer.addSample(ch, i, s);
    }
    return;
  }

  // Pink aproximado (Voss-McCartney simplificado).
  for (int i = 0; i < n; ++i)
  {
    pinkIndex_ = (pinkIndex_ + 1) & 15;
    const std::uint32_t white = (std::uint32_t) (juce::Random::getSystemRandom().nextInt());
    pinkRunning_ -= pinkRows_[pinkIndex_];
    pinkRows_[pinkIndex_] = white;
    pinkRunning_ += white;
    const float s = ((float) ((int) (pinkRunning_ >> 16)) / 32768.0f) * gainLin_ * 0.25f;
    for (int ch = 0; ch < chans; ++ch)
      buffer.addSample(ch, i, s);
  }
}
}

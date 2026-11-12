#include "media/ClipRegion.h"

#include <cmath>

namespace cuedeck::media
{
juce::int64 samplesFromSeconds(double seconds, double sampleRate) noexcept
{
  if (sampleRate <= 0.0 || seconds <= 0.0)
    return 0;
  return (juce::int64) std::llround(seconds * sampleRate);
}

double secondsFromSamples(juce::int64 samples, double sampleRate) noexcept
{
  if (sampleRate <= 0.0 || samples <= 0)
    return 0.0;
  return (double) samples / sampleRate;
}

double ClipRegion::startSec(double sampleRate) const noexcept
{
  return secondsFromSamples(startSample, sampleRate);
}

double ClipRegion::lengthSec(double sampleRate) const noexcept
{
  return secondsFromSamples(lengthSamples, sampleRate);
}

double ClipRegion::endSec(double sampleRate) const noexcept
{
  return startSec(sampleRate) + lengthSec(sampleRate);
}

double ClipRegion::fadeInSec(double sampleRate) const noexcept
{
  return secondsFromSamples(fadeInSamples, sampleRate);
}

double ClipRegion::fadeOutSec(double sampleRate) const noexcept
{
  return secondsFromSamples(fadeOutSamples, sampleRate);
}

juce::String ClipRegion::displayName() const
{
  if (assetPath.isEmpty())
    return {};

  const auto slash = juce::jmax(assetPath.lastIndexOfChar('/'),
                                assetPath.lastIndexOfChar('\\'));
  return slash >= 0 ? assetPath.substring(slash + 1) : assetPath;
}
}

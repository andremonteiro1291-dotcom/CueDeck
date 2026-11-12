#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::media
{
/** Região de clip não destrutiva: referencia um asset e decisões de edição em amostras. */
struct ClipRegion
{
  juce::String id;
  juce::String assetPath;
  juce::String trackId;
  juce::int64 startSample { 0 };
  juce::int64 lengthSamples { 0 };
  double gainDb { 0.0 };
  juce::int64 fadeInSamples { 0 };
  juce::int64 fadeOutSamples { 0 };
  /** Offset no ficheiro de origem (trim não destrutivo). */
  juce::int64 sourceOffsetSamples { 0 };

  double startSec(double sampleRate) const noexcept;
  double lengthSec(double sampleRate) const noexcept;
  double endSec(double sampleRate) const noexcept;
  double fadeInSec(double sampleRate) const noexcept;
  double fadeOutSec(double sampleRate) const noexcept;

  /** Nome legível a partir do caminho (ex.: abertura.wav). */
  juce::String displayName() const;
};

juce::int64 samplesFromSeconds(double seconds, double sampleRate) noexcept;
double secondsFromSamples(juce::int64 samples, double sampleRate) noexcept;
}

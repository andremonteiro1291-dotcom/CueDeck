#pragma once

#include "app/Utf8.h"

#include <juce_core/juce_core.h>

namespace cuedeck::ui
{
enum class RemainingWarnLevel
{
  None = 0,
  Warn30 = 1,
  Warn10 = 2,
  Warn5 = 3
};

struct ShowWarnThresholds
{
  bool enabled = true;
  double warn30Sec = 30.0;
  double warn10Sec = 10.0;
  double warn5Sec = 5.0;
};

inline juce::String formatShowClock(double sec)
{
  const int total = juce::jmax(0, (int) std::floor(sec + 0.5));
  const int m = total / 60;
  const int s = total % 60;
  return juce::String::formatted("%d:%02d", m, s);
}

inline juce::String formatRemainingClock(double sec)
{
  return cuedeck::u8s(u8"\u2212") + formatShowClock(sec);
}

/** Limiares só se forem estritamente inferiores à duração inicial do clip. */
inline RemainingWarnLevel remainingWarnLevel(double remainingSec,
                                            double initialDurationSec,
                                            const ShowWarnThresholds& t)
{
  if (! t.enabled || remainingSec < 0.0)
    return RemainingWarnLevel::None;
  auto armed = [&](double thr)
  {
    return thr > 0.0 && thr < initialDurationSec && remainingSec <= thr;
  };
  if (armed(t.warn5Sec))
    return RemainingWarnLevel::Warn5;
  if (armed(t.warn10Sec))
    return RemainingWarnLevel::Warn10;
  if (armed(t.warn30Sec))
    return RemainingWarnLevel::Warn30;
  return RemainingWarnLevel::None;
}
}

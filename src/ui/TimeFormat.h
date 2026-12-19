#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

namespace cuedeck::ui
{
/**
 * Relógio de duração para a UI de show/edição.
 * &lt; 1 h → M:SS.d (ex. 5:18.4); ≥ 1 h → H:MM:SS.d.
 * Décimos obrigatórios quando ≠ 0: sem eles, IN/OUT no mesmo segundo
 * colapsavam (end==start) e o motor tocava até ao EOF.
 * Nunca segundos totais crus.
 */
inline juce::String formatDurationClock(double sec)
{
  if (! std::isfinite(sec) || sec < 0.0)
    sec = 0.0;

  // Arredonda a décimos para o round-trip com parse ser estável.
  const int totalTenths = (int) std::llround(sec * 10.0);
  const int tenths = ((totalTenths % 10) + 10) % 10;
  const int totalSec = totalTenths / 10;
  const int h = totalSec / 3600;
  const int m = (totalSec % 3600) / 60;
  const int s = totalSec % 60;
  if (h > 0)
  {
    if (tenths != 0)
      return juce::String::formatted("%d:%02d:%02d.%d", h, m, s, tenths);
    return juce::String::formatted("%d:%02d:%02d", h, m, s);
  }
  if (tenths != 0)
    return juce::String::formatted("%d:%02d.%d", m, s, tenths);
  return juce::String::formatted("%d:%02d", m, s);
}

/** Aceita «5:18», «5:18.4», «1:05:18.2» ou um número simples (segundos, legado). */
inline double parseDurationClock(const juce::String& text)
{
  auto trimmed = text.trim().replaceCharacter(',', '.');
  if (trimmed.isEmpty())
    return 0.0;

  juce::StringArray parts;
  parts.addTokens(trimmed, ":", "");
  parts.removeEmptyStrings(true);
  if (parts.isEmpty())
    return 0.0;

  if (parts.size() == 1)
    return juce::jmax(0.0, parts[0].getDoubleValue());

  if (parts.size() == 2)
  {
    const double m = juce::jmax(0.0, parts[0].getDoubleValue());
    const double s = juce::jmax(0.0, parts[1].getDoubleValue());
    return m * 60.0 + s;
  }

  const int n = parts.size();
  const double h = juce::jmax(0.0, parts[n - 3].getDoubleValue());
  const double m = juce::jmax(0.0, parts[n - 2].getDoubleValue());
  const double s = juce::jmax(0.0, parts[n - 1].getDoubleValue());
  return h * 3600.0 + m * 60.0 + s;
}
}

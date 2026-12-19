#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

namespace cuedeck::audio
{
/** Duracao minima de uma regiao OUT intencional (handles da UI). */
inline constexpr double kMinExplicitRegionSec = 0.10;

/**
 * Contrato da regiao de reproducao (IN/OUT):
 * - endSec == 0                    -> ate ao EOF (lengthSec)
 * - endSec ~= lengthSec            -> EOF (OUT no fim do ficheiro)
 * - endSec > startSec (+ min)      -> fim explicito (OUT)
 * - endSec > 0 && endSec <= start  -> EOF (dados colapsados / legado)
 * - 0 < (end-start) < minimo       -> EOF (cura de builds que gravavam 50 ms)
 */
inline bool hasExplicitRegionEnd(double startSec, double endSec) noexcept
{
  if (! std::isfinite(endSec) || endSec <= 0.0)
    return false;
  const double start = std::isfinite(startSec) ? juce::jmax(0.0, startSec) : 0.0;
  return (endSec - start) >= kMinExplicitRegionSec;
}

/** Fim efectivo em segundos de ficheiro. lengthSec pode ser 0 se ainda desconhecido. */
inline double resolvedRegionEndSec(double startSec, double endSec, double lengthSec) noexcept
{
  const double start = std::isfinite(startSec) ? juce::jmax(0.0, startSec) : 0.0;
  if (! hasExplicitRegionEnd(start, endSec))
    return juce::jmax(0.0, lengthSec);

  double end = endSec;
  if (lengthSec > 0.0 && end > lengthSec)
    end = lengthSec;
  return juce::jmax(start, end);
}

/** Normaliza start/end a entrada do play (mutavel). Regioes invalidas/minimas/EOF -> 0. */
inline void normalizePlayRegion(double& startSec, double& endSec, double lengthSec) noexcept
{
  if (! std::isfinite(startSec) || startSec < 0.0)
    startSec = 0.0;
  if (! std::isfinite(endSec) || endSec < 0.0)
    endSec = 0.0;
  if (lengthSec > 0.0 && endSec > lengthSec)
    endSec = lengthSec;
  // OUT no (ou quase no) fim do ficheiro = EOF. Evita caminho "constrain"
  // fragil com seek MP3 e equivale ao snap da UI (end -> 0).
  if (lengthSec > 0.0 && endSec > 0.0 && std::abs(endSec - lengthSec) < 0.05)
    endSec = 0.0;
  if (endSec > 0.0 && (endSec - startSec) < kMinExplicitRegionSec)
    endSec = 0.0;
}
}
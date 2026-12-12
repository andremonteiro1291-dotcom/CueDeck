#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace cuedeck::control
{
/** Plano de tempos para GO replace (crossfade coordenado). */
struct CrossfadeTimes
{
  /** Fade-in a aplicar na cue nova (pode diferir do fadeInSec da definição). */
  double newFadeInSec = 0.0;
  /**
   * Fade-out por cada voz anterior (mesma ordem que previousFadeOutSecs de entrada).
   * Vazio se não houver anteriores.
   */
  std::vector<double> previousOutSecs;
  /** true quando todos os outs (e o in resultante) são 0 → stop imediato. */
  bool immediate = false;
};

/**
 * Escolha dos tempos de crossfade no GO com stopPreviousOnGo:
 * - se newFadeInSec > 0: esse valor para outs e para o in;
 * - se newFadeInSec == 0: cada anterior usa o seu fadeOutSec; o in = max desses outs;
 * - se não há anteriores ou todos os outs são 0: immediate (sem rampa de 100 ms do Stop All).
 */
inline CrossfadeTimes computeCrossfadeTimes(double newFadeInSec,
                                           const std::vector<double>& previousFadeOutSecs)
{
  CrossfadeTimes result;
  result.previousOutSecs.reserve(previousFadeOutSecs.size());

  const double inSec = std::isfinite(newFadeInSec) ? std::max(0.0, newFadeInSec) : 0.0;

  if (previousFadeOutSecs.empty())
  {
    result.newFadeInSec = inSec;
    result.immediate = false;
    return result;
  }

  if (inSec > 0.0)
  {
    result.newFadeInSec = inSec;
    result.previousOutSecs.assign(previousFadeOutSecs.size(), inSec);
    result.immediate = false;
    return result;
  }

  double maxOut = 0.0;
  for (double out : previousFadeOutSecs)
  {
    const double clamped = std::isfinite(out) ? std::max(0.0, out) : 0.0;
    result.previousOutSecs.push_back(clamped);
    maxOut = std::max(maxOut, clamped);
  }

  result.newFadeInSec = maxOut;
  result.immediate = maxOut <= 0.0;
  return result;
}
}

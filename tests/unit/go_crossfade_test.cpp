#include "control/GoCrossfade.h"
#include "control/GoDebounce.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
int fail(const char* message)
{
  std::cerr << message << '\n';
  return 1;
}

bool near(double a, double b, double eps = 1.0e-9)
{
  return std::abs(a - b) <= eps;
}
}

int main()
{
  using cuedeck::control::computeCrossfadeTimes;
  using cuedeck::control::shouldAcceptGo;

  // Sem anteriores: mantém o fade-in da cue nova.
  {
    const auto plan = computeCrossfadeTimes(1.5, {});
    if (! near(plan.newFadeInSec, 1.5) || ! plan.previousOutSecs.empty() || plan.immediate)
      return fail("empty_previous_keeps_fade_in");
  }

  // fadeIn > 0: outs e in usam o mesmo valor.
  {
    const auto plan = computeCrossfadeTimes(2.0, { 0.5, 3.0, 0.0 });
    if (! near(plan.newFadeInSec, 2.0) || plan.immediate || plan.previousOutSecs.size() != 3)
      return fail("shared_fade_in_failed");
    for (double out : plan.previousOutSecs)
      if (! near(out, 2.0))
        return fail("shared_fade_out_mismatch");
  }

  // fadeIn == 0: cada anterior usa o seu out; in = max.
  {
    const auto plan = computeCrossfadeTimes(0.0, { 0.25, 1.0, 0.5 });
    if (plan.immediate || ! near(plan.newFadeInSec, 1.0) || plan.previousOutSecs.size() != 3)
      return fail("per_cue_out_failed");
    if (! near(plan.previousOutSecs[0], 0.25)
        || ! near(plan.previousOutSecs[1], 1.0)
        || ! near(plan.previousOutSecs[2], 0.5))
      return fail("per_cue_out_values");
  }

  // Tudo a zero → stop imediato.
  {
    const auto plan = computeCrossfadeTimes(0.0, { 0.0, 0.0 });
    if (! plan.immediate || ! near(plan.newFadeInSec, 0.0))
      return fail("immediate_all_zero_failed");
  }

  // Debounce: 0 ms aceita sempre.
  if (! shouldAcceptGo(1000, 999, 0) || ! shouldAcceptGo(1000, 1000, 0))
    return fail("debounce_zero_should_accept");

  // Primeira aceitação (last <= 0).
  if (! shouldAcceptGo(500, 0, 250))
    return fail("debounce_first_accept");

  // Dentro da janela: rejeita.
  if (shouldAcceptGo(600, 500, 250))
    return fail("debounce_inside_window");

  // No limiar e depois: aceita.
  if (! shouldAcceptGo(750, 500, 250) || ! shouldAcceptGo(1000, 500, 250))
    return fail("debounce_after_window");

  std::cout << "go_crossfade_ok\n";
  return 0;
}

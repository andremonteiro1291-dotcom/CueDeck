#pragma once

#include <cstdint>

namespace cuedeck::control
{
/**
 * Porta única do GO: aceita se debounceMs <= 0 ou se passou o intervalo desde lastAcceptedMs.
 * nowMs e lastAcceptedMs na mesma unidade (ex. Time::getMillisecondCounterHiRes()).
 */
inline bool shouldAcceptGo(std::int64_t nowMs, std::int64_t lastAcceptedMs, int debounceMs) noexcept
{
  if (debounceMs <= 0)
    return true;
  if (lastAcceptedMs <= 0)
    return true;
  return (nowMs - lastAcceptedMs) >= (std::int64_t) debounceMs;
}
}

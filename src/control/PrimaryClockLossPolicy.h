#pragma once

#include <juce_core/juce_core.h>
#include "app/Utf8.h"

namespace cuedeck::control
{
/** Política quando o lock LTC/MTC externo cai (prompt M5). */
enum class PrimaryClockLossAction
{
  StopAll,           // Parar transporte/vozes
  ContinueInternal   // Continuar com TC interno (omissão)
};

inline PrimaryClockLossAction parsePrimaryClockLossPolicy(const juce::String& raw) noexcept
{
  if (raw.equalsIgnoreCase("StopAll") || raw.equalsIgnoreCase("Parar"))
    return PrimaryClockLossAction::StopAll;
  return PrimaryClockLossAction::ContinueInternal;
}

inline juce::String primaryClockLossPolicyId(PrimaryClockLossAction action) noexcept
{
  return action == PrimaryClockLossAction::StopAll ? "StopAll" : "ContinueInternal";
}

struct PrimaryClockLossDecision
{
  bool stopAll = false;
  juce::String statusPt;
};

inline PrimaryClockLossDecision decidePrimaryClockLoss(PrimaryClockLossAction action) noexcept
{
  PrimaryClockLossDecision d;
  if (action == PrimaryClockLossAction::StopAll)
  {
    d.stopAll = true;
    d.statusPt = cuedeck::u8s(
      u8"Relógio externo perdido: política StopAll — transporte parado. TC interno disponível.");
  }
  else
  {
    d.stopAll = false;
    d.statusPt = cuedeck::u8s(
      u8"Relógio externo perdido: política ContinueInternal — a continuar com TC interno.");
  }
  return d;
}
}

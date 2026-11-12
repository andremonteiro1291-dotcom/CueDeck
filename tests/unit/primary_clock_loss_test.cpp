#include "control/PrimaryClockLossPolicy.h"

#include <iostream>

int main()
{
  using cuedeck::control::PrimaryClockLossAction;
  using cuedeck::control::decidePrimaryClockLoss;
  using cuedeck::control::parsePrimaryClockLossPolicy;
  using cuedeck::control::primaryClockLossPolicyId;

  if (parsePrimaryClockLossPolicy("StopAll") != PrimaryClockLossAction::StopAll)
  {
    std::cerr << "parse StopAll falhou\n";
    return 1;
  }
  if (parsePrimaryClockLossPolicy("") != PrimaryClockLossAction::ContinueInternal
      || parsePrimaryClockLossPolicy("ContinueInternal") != PrimaryClockLossAction::ContinueInternal)
  {
    std::cerr << "omissão ContinueInternal falhou\n";
    return 1;
  }

  const auto stop = decidePrimaryClockLoss(PrimaryClockLossAction::StopAll);
  if (! stop.stopAll || stop.statusPt.isEmpty())
  {
    std::cerr << "decisão StopAll incorrecta\n";
    return 1;
  }

  const auto cont = decidePrimaryClockLoss(PrimaryClockLossAction::ContinueInternal);
  if (cont.stopAll || cont.statusPt.isEmpty())
  {
    std::cerr << "decisão ContinueInternal incorrecta\n";
    return 1;
  }

  if (primaryClockLossPolicyId(PrimaryClockLossAction::StopAll) != "StopAll")
  {
    std::cerr << "id StopAll incorrecto\n";
    return 1;
  }

  std::cout << "primary_clock_loss_ok\n";
  return 0;
}

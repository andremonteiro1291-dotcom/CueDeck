#include "failover/FailoverAuthority.h"

#include <iostream>

namespace
{
int fail(const char* msg)
{
  std::cerr << "failover_authority_test: " << msg << "\n";
  return 1;
}
}

int main()
{
  using namespace cuedeck::failover;

  FailoverAuthority auth;
  auth.setSessionId("sess-p0");
  auth.setIdentity(MachineIdentity::B);
  auth.setRole(AuthorityRole::Reserva);
  auth.setTakeoverMode(TakeoverMode::Manual);

  if (auth.canDispatchShowCommands() || auth.canEditProject())
    return fail("reserve must not dispatch/edit");
  if (! auth.canRequestTakeover() || ! auth.canEditLocalOutputs())
    return fail("reserve local rights");

  // Perda de rede nunca promove
  if (auth.onNetworkLoss() != AuthorityDecision::KeepPrincipal)
    return fail("network loss must keep principal");
  if (auth.role() != AuthorityRole::Reserva)
    return fail("role unchanged after network loss");

  // Manual sem confirmação de isolamento → rejeitado
  if (auth.requestManualTakeover(false) != AuthorityDecision::Rejected)
    return fail("manual without confirm");

  // Manual com confirmação → promove e sobe época
  const auto epoch0 = auth.epoch();
  if (auth.requestManualTakeover(true) != AuthorityDecision::TransferToReserve)
    return fail("manual takeover");
  if (! auth.hasAuthority() || auth.epoch() != epoch0 + 1)
    return fail("epoch/principal after manual");

  // Automático sem prova de crash → rejeitado
  auth.setRole(AuthorityRole::Reserva);
  auth.setTakeoverMode(TakeoverMode::Automatic);
  if (auth.tryAutomaticPromotion(true, false) != AuthorityDecision::Rejected)
    return fail("auto without proof");
  if (auth.tryAutomaticPromotion(true, true) != AuthorityDecision::TransferToReserve)
    return fail("auto with proof");

  // Semiautomático: manter A
  auth.setRole(AuthorityRole::Principal);
  auth.setTakeoverMode(TakeoverMode::Semiautomatic);
  if (auth.resolveSemiautomatic(AuthorityDecision::KeepPrincipal, false)
      != AuthorityDecision::KeepPrincipal)
    return fail("semi keep");
  if (auth.hasAuthority() != true)
    return fail("still principal");

  // Semiautomático: peer já resolveu → não duplicar
  if (auth.resolveSemiautomatic(AuthorityDecision::TransferToReserve, true)
      != AuthorityDecision::Rejected)
    return fail("semi peer resolved");

  return 0;
}

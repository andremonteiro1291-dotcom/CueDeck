#include "failover/FailoverAuthority.h"
#include "app/Utf8.h"

namespace cuedeck::failover
{
void FailoverAuthority::reset()
{
  sessionId_.clear();
  identity_ = MachineIdentity::Unknown;
  role_ = AuthorityRole::Off;
  mode_ = TakeoverMode::Manual;
  epoch_ = 0;
  reacquireBlocked_ = false;
  incidentOpen_ = false;
}

void FailoverAuthority::setSessionId(const juce::String& id)
{
  sessionId_ = id;
}

void FailoverAuthority::setRole(AuthorityRole role) noexcept
{
  role_ = role;
  if (role == AuthorityRole::Off)
    incidentOpen_ = false;
}

AuthorityDecision FailoverAuthority::requestManualTakeover(bool operatorConfirmedIsolatedPrimary)
{
  if (! canRequestTakeover())
    return AuthorityDecision::Rejected;
  if (! operatorConfirmedIsolatedPrimary)
    return AuthorityDecision::Rejected;

  becomePrincipalAfterTransfer();
  return AuthorityDecision::TransferToReserve;
}

AuthorityDecision FailoverAuthority::resolveSemiautomatic(AuthorityDecision localChoice,
                                                         bool peerAlreadyResolved)
{
  if (mode_ != TakeoverMode::Semiautomatic)
    return AuthorityDecision::Rejected;

  if (peerAlreadyResolved)
  {
    incidentOpen_ = false;
    return AuthorityDecision::Rejected;
  }

  incidentOpen_ = true;

  if (localChoice == AuthorityDecision::KeepPrincipal)
  {
    incidentOpen_ = false;
    return AuthorityDecision::KeepPrincipal;
  }

  if (localChoice == AuthorityDecision::TransferToReserve)
  {
    if (role_ == AuthorityRole::Reserva)
      becomePrincipalAfterTransfer();
    else if (role_ == AuthorityRole::Principal)
      becomeReserveAfterYield();
    incidentOpen_ = false;
    return AuthorityDecision::TransferToReserve;
  }

  // Sem decisão válida: manter A (principal).
  return AuthorityDecision::KeepPrincipal;
}

AuthorityDecision FailoverAuthority::tryAutomaticPromotion(bool reserveReady,
                                                          bool authenticatedCrashProof)
{
  if (mode_ != TakeoverMode::Automatic)
    return AuthorityDecision::Rejected;
  if (role_ != AuthorityRole::Reserva)
    return AuthorityDecision::Rejected;
  if (! reserveReady || ! authenticatedCrashProof)
    return AuthorityDecision::Rejected;

  becomePrincipalAfterTransfer();
  return AuthorityDecision::TransferToReserve;
}

AuthorityDecision FailoverAuthority::onNetworkLoss() noexcept
{
  // Regra inviolável: perda de cabo / PC inacessível nunca promove.
  return AuthorityDecision::KeepPrincipal;
}

void FailoverAuthority::becomePrincipalAfterTransfer()
{
  role_ = AuthorityRole::Principal;
  ++epoch_;
  reacquireBlocked_ = false;
  incidentOpen_ = false;
}

void FailoverAuthority::becomeReserveAfterYield()
{
  role_ = AuthorityRole::Reserva;
  incidentOpen_ = false;
}

juce::String FailoverAuthority::statusLabelPt() const
{
  switch (role_)
  {
    case AuthorityRole::Off:
      return cuedeck::u8s(u8"Desligado");
    case AuthorityRole::Principal:
      return cuedeck::u8s(u8"Principal");
    case AuthorityRole::Reserva:
      return cuedeck::u8s(u8"Reserva");
  }
  return cuedeck::u8s(u8"Desligado");
}
}

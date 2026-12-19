#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>

namespace cuedeck::failover
{
/** Identidade de instalação (A/B); a função principal/reserva é reversível. */
enum class MachineIdentity
{
  Unknown,
  A,
  B
};

/** Função actual na sessão (não confundir com identidade). */
enum class AuthorityRole
{
  Off,
  Principal,
  Reserva
};

/** Modo de passagem de controlo (plano P6; política já centralizada aqui). */
enum class TakeoverMode
{
  Manual,
  Semiautomatic,
  Automatic
};

enum class AuthorityDecision
{
  KeepPrincipal,
  TransferToReserve,
  Rejected
};

/**
 * Decisão de autoridade fora da UI.
 * Perda de rede, ausência de Watchdog ou estado antigo NUNCA bastam para promoção automática.
 */
class FailoverAuthority
{
public:
  void reset();

  void setSessionId(const juce::String& id);
  juce::String sessionId() const { return sessionId_; }

  void setIdentity(MachineIdentity id) noexcept { identity_ = id; }
  MachineIdentity identity() const noexcept { return identity_; }

  void setRole(AuthorityRole role) noexcept;
  AuthorityRole role() const noexcept { return role_; }

  void setTakeoverMode(TakeoverMode mode) noexcept { mode_ = mode; }
  TakeoverMode takeoverMode() const noexcept { return mode_; }

  /** Época monotónica; incrementa em cada transferência bem-sucedida. */
  std::uint64_t epoch() const noexcept { return epoch_; }

  bool isActive() const noexcept { return role_ != AuthorityRole::Off; }
  bool hasAuthority() const noexcept { return role_ == AuthorityRole::Principal; }

  /** GO/STOP/edição/comandos web — só o principal. */
  bool canDispatchShowCommands() const noexcept { return hasAuthority(); }
  bool canEditProject() const noexcept { return hasAuthority(); }

  /** Reserva: monitorização, saídas locais e pedido de Assumir. */
  bool canEditLocalOutputs() const noexcept { return role_ == AuthorityRole::Reserva || hasAuthority(); }
  bool canRequestTakeover() const noexcept { return role_ == AuthorityRole::Reserva; }

  /**
   * Pedido manual de Assumir (img 14). Exige confirmação explícita no chamador.
   * Não promove só por perda de rede (img 15).
   */
  AuthorityDecision requestManualTakeover(bool operatorConfirmedIsolatedPrimary);

  /**
   * Decisão semiautomática: primeira resposta válida encerra o incidente.
   * Sem decisão, manter principal.
   */
  AuthorityDecision resolveSemiautomatic(AuthorityDecision localChoice, bool peerAlreadyResolved);

  /**
   * Promoção automática: só com prova autenticada de crash (Watchdog).
   * Sem prova → Rejected (nunca presumir exclusão).
   */
  AuthorityDecision tryAutomaticPromotion(bool reserveReady, bool authenticatedCrashProof);

  /** Perda de rede / cabo: nunca promove. */
  AuthorityDecision onNetworkLoss() noexcept;

  /** Após promoção bem-sucedida nesta máquina. */
  void becomePrincipalAfterTransfer();

  /** Após ceder: fica reserva bloqueada até nova autoridade. */
  void becomeReserveAfterYield();

  /** Impede reaquisição no arranque após falha (persistência virá em P6). */
  void setReacquireBlocked(bool blocked) noexcept { reacquireBlocked_ = blocked; }
  bool reacquireBlocked() const noexcept { return reacquireBlocked_; }

  juce::String statusLabelPt() const;

private:
  juce::String sessionId_;
  MachineIdentity identity_ { MachineIdentity::Unknown };
  AuthorityRole role_ { AuthorityRole::Off };
  TakeoverMode mode_ { TakeoverMode::Manual };
  std::uint64_t epoch_ { 0 };
  bool reacquireBlocked_ { false };
  bool incidentOpen_ { false };
};
}

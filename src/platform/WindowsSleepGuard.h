#pragma once

namespace cuedeck::platform
{
/**
 * Impede suspensão / ecrã off enquanto a sessão de espetáculo está activa.
 * Em Windows usa SetThreadExecutionState; noutras plataformas é no-op.
 * Não altera políticas de energia globais do sistema.
 */
class WindowsSleepGuard
{
public:
  WindowsSleepGuard() = default;
  ~WindowsSleepGuard() { setShowActive(false); }

  void setShowActive(bool active) noexcept;
  bool isShowActive() const noexcept { return active; }

private:
  bool active = false;
};
}

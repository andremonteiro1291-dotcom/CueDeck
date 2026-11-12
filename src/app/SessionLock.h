#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::app
{
/**
 * Ficheiro de sessão: se existir no arranque, a sessão anterior não fechou limpo.
 * A reabertura continua parada (sem autoplay). Sem telemetria.
 */
class SessionLock
{
public:
  SessionLock();
  ~SessionLock();

  bool previousSessionCrashed() const noexcept { return previousCrash; }
  juce::File lockFile() const { return file; }
  void clearCleanly();

private:
  juce::File file;
  bool previousCrash = false;
  bool cleared = false;
};
}

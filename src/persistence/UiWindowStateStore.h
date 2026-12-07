#pragma once

#include "persistence/ProjectStore.h"

#include <juce_core/juce_core.h>

namespace cuedeck::persistence
{
/** Serialização e cópia por máquina do estado da janela (AppPaths::localRoot). */
struct UiWindowStateStore
{
  static juce::var toVar(const UiWindowState& state);
  static UiWindowState fromVar(const juce::var& v);

  static juce::File machineFile();
  static void saveMachine(const UiWindowState& state);
  static UiWindowState loadMachine();

  /**
   * Ao abrir: projecto se present; senão máquina; senão defaults.
   */
  static UiWindowState resolveForOpen(const UiWindowState& fromProject);
};
}

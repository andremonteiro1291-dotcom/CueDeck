#pragma once

#include "persistence/ProjectStore.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::persistence
{
/**
 * Histórico de snapshots da lista de cues (edições estruturais).
 * Não cobre transporte (GO/Stop/pads). Limite fixo; limpar ao abrir projecto.
 */
class ProjectUndoStack
{
public:
  static constexpr int kMaxDepth = 50;

  void clear();
  /** Guarda o estado actual antes de uma mutação. */
  void pushBeforeChange(const std::vector<CueDefinition>& cues);
  bool canUndo() const noexcept { return ! undo_.empty(); }
  bool canRedo() const noexcept { return ! redo_.empty(); }

  /** Aplica undo: devolve o snapshot a restaurar; o estado actual vai para redo. */
  bool undo(std::vector<CueDefinition>& currentInOut);
  bool redo(std::vector<CueDefinition>& currentInOut);

private:
  std::vector<std::vector<CueDefinition>> undo_;
  std::vector<std::vector<CueDefinition>> redo_;
};
}

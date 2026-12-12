#include "persistence/ProjectUndoStack.h"

namespace cuedeck::persistence
{
void ProjectUndoStack::clear()
{
  undo_.clear();
  redo_.clear();
}

void ProjectUndoStack::pushBeforeChange(const std::vector<CueDefinition>& cues)
{
  undo_.push_back(cues);
  if ((int) undo_.size() > kMaxDepth)
    undo_.erase(undo_.begin());
  redo_.clear();
}

bool ProjectUndoStack::undo(std::vector<CueDefinition>& currentInOut)
{
  if (undo_.empty())
    return false;
  redo_.push_back(currentInOut);
  currentInOut = std::move(undo_.back());
  undo_.pop_back();
  return true;
}

bool ProjectUndoStack::redo(std::vector<CueDefinition>& currentInOut)
{
  if (redo_.empty())
    return false;
  undo_.push_back(currentInOut);
  currentInOut = std::move(redo_.back());
  redo_.pop_back();
  return true;
}
}

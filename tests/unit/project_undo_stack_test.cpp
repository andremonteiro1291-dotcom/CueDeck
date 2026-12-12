#include "persistence/ProjectUndoStack.h"

#include <iostream>

namespace
{
int fail(const char* message)
{
  std::cerr << message << '\n';
  return 1;
}

cuedeck::persistence::CueDefinition makeCue(const juce::String& id, const juce::String& name)
{
  cuedeck::persistence::CueDefinition c;
  c.id = id;
  c.name = name;
  c.type = "Audio";
  return c;
}
}

int main()
{
  using cuedeck::persistence::ProjectUndoStack;

  ProjectUndoStack stack;
  std::vector<cuedeck::persistence::CueDefinition> cues;
  cues.push_back(makeCue("a", "One"));

  stack.pushBeforeChange(cues);
  cues.push_back(makeCue("b", "Two"));
  stack.pushBeforeChange(cues);
  cues[0].name = "Renamed";

  if (! stack.canUndo())
    return fail("expected_can_undo");

  if (! stack.undo(cues) || cues.size() != 2 || cues[0].name != "One")
    return fail("undo_to_two_cues_failed");

  if (! stack.undo(cues) || cues.size() != 1)
    return fail("undo_to_one_cue_failed");

  if (! stack.canRedo())
    return fail("expected_can_redo");

  if (! stack.redo(cues) || cues.size() != 2)
    return fail("redo_failed");

  stack.clear();
  if (stack.canUndo() || stack.canRedo())
    return fail("clear_failed");

  // Limite de profundidade.
  cues = { makeCue("x", "X") };
  for (int i = 0; i < ProjectUndoStack::kMaxDepth + 10; ++i)
  {
    stack.pushBeforeChange(cues);
    cues[0].name = "n" + juce::String(i);
  }
  int steps = 0;
  while (stack.undo(cues))
    ++steps;
  if (steps != ProjectUndoStack::kMaxDepth)
    return fail("max_depth_not_respected");

  std::cout << "project_undo_stack_test OK\n";
  return 0;
}

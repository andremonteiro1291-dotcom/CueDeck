#include "persistence/ProjectStore.h"

#include <iostream>

#include <juce_core/juce_core.h>

static const cuedeck::persistence::SnapshotDefinition* findSnapshot(
  const cuedeck::persistence::Project& project,
  const juce::String& idOrName)
{
  for (const auto& s : project.snapshots)
    if (s.id == idOrName || s.name.equalsIgnoreCase(idOrName))
      return &s;
  return nullptr;
}

int main()
{
  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  const auto* byId = findSnapshot(project, "snap.demo.quiet");
  if (byId == nullptr || byId->busGains.size() < 2)
  {
    std::cerr << "snapshot demo em falta\n";
    return 1;
  }

  const auto* byName = findSnapshot(project, juce::String::fromUTF8("Demo quieto"));
  if (byName == nullptr || byName->id != "snap.demo.quiet")
  {
    std::cerr << "lookup por nome falhou\n";
    return 1;
  }

  if (findSnapshot(project, "snap.inexistente") != nullptr)
  {
    std::cerr << "lookup fantasma aceite\n";
    return 1;
  }

  bool hasSnapshotCue = false;
  for (const auto& c : project.cues)
  {
    if (c.type.equalsIgnoreCase("Snapshot") && c.mediaPath == "snap.demo.quiet")
    {
      hasSnapshotCue = true;
      break;
    }
  }
  if (! hasSnapshotCue)
  {
    std::cerr << "cue Snapshot de demo em falta\n";
    return 1;
  }

  std::cout << "snapshot_recall_ok\n";
  return 0;
}

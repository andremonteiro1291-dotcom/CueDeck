#include "persistence/ProjectStore.h"

#include <cmath>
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

  cuedeck::persistence::ProjectStore store;
  store.setProject(std::move(project));
  store.getProjectMutable().buses[0].gainDb = -9.5;
  const auto capturedId = store.captureBusGainsSnapshot({}, "Capturado");
  if (capturedId.isEmpty())
  {
    std::cerr << "captureBusGainsSnapshot falhou\n";
    return 1;
  }
  const auto* captured = findSnapshot(store.getProject(), capturedId);
  if (captured == nullptr || captured->busGains.empty()
      || std::abs(captured->busGains[0].gainDb - (-9.5)) > 1.0e-9)
  {
    std::cerr << "capture não reflectiu gain do bus\n";
    return 1;
  }
  const auto again = store.captureBusGainsSnapshot(capturedId, "Capturado 2");
  if (again != capturedId || store.getProject().snapshots.size() < 2)
  {
    std::cerr << "actualização de snapshot por id falhou\n";
    return 1;
  }

  std::cout << "snapshot_recall_ok\n";
  return 0;
}

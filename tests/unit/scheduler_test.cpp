#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>

int main()
{
  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  cuedeck::cues::CueScheduler scheduler;
  scheduler.setCues(project.cues);

  const auto* first = scheduler.selectedCue();
  if (first == nullptr || first->number != "01")
  {
    std::cerr << "Selecção inicial inválida\n";
    return 1;
  }

  // Select não é play e não muda a standby.
  scheduler.selectByIndex(1);
  if (scheduler.lastActionWasPlay() || scheduler.standbyIndex() != 0)
  {
    std::cerr << "Select não deve tocar nem armar a standby\n";
    return 1;
  }

  auto req = scheduler.go();
  if (! req.has_value() || req->cueId != first->id || ! scheduler.lastActionWasPlay())
  {
    std::cerr << "GO deveria disparar a standby (cue 01)\n";
    return 1;
  }

  if (scheduler.selectedIndex() != 1 || scheduler.standbyIndex() != 1)
  {
    std::cerr << "GO não deve mexer na selecção e deve avançar a standby\n";
    return 1;
  }

  const auto genBefore = scheduler.currentGeneration();
  scheduler.invalidateGenerations();
  if (scheduler.currentGeneration() == genBefore)
  {
    std::cerr << "Panic/invalidate deveria mudar generation\n";
    return 1;
  }

  std::cout << "scheduler_go_ok\n";
  return 0;
}

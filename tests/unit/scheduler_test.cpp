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

  // Select não é play
  scheduler.selectByIndex(1);
  if (scheduler.lastActionWasPlay())
  {
    std::cerr << "Select não deve marcar play\n";
    return 1;
  }

  auto req = scheduler.go();
  if (! req.has_value() || ! scheduler.lastActionWasPlay())
  {
    std::cerr << "GO deveria disparar play\n";
    return 1;
  }

  // Após GO na cue 02, selecção avança para 03
  const auto* next = scheduler.selectedCue();
  if (next == nullptr || next->number != "03")
  {
    std::cerr << "GO deveria avançar a selecção\n";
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

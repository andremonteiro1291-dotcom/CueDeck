#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>
#include <vector>

// Grupo no CueScheduler, sem AudioEngine.
// Group sem childCueIds: go() não devolve pedido e a standby fica.
// Group com filhos: go() devolve a cue do grupo (transição Manual) e avança uma posição.
// A verificação de ficheiros dos filhos fica no CommandDispatcher.

namespace
{
int fail(const char* message)
{
  std::cerr << message << '\n';
  return 1;
}

cuedeck::persistence::CueDefinition makeCue(const char* id,
                                            const char* number,
                                            const char* name,
                                            const juce::String& mediaPath)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = name;
  cue.type = "Audio";
  cue.mediaPath = mediaPath;
  cue.transition = "Manual";
  cue.busSends.push_back({ "bus.pa", 0.0 });
  return cue;
}
}

int main()
{
  auto emptyGroup = makeCue("group-empty", "G0", "Grupo vazio", {});
  emptyGroup.type = "Group";
  auto afterEmpty = makeCue("after-empty", "01", "Depois do vazio", "assets/demo/a.wav");

  cuedeck::cues::CueScheduler emptyScheduler;
  emptyScheduler.setCues({ emptyGroup, afterEmpty });
  emptyScheduler.selectByIndex(1);
  emptyScheduler.armStandby(0);
  const int standbyBeforeEmpty = emptyScheduler.standbyIndex();
  auto emptyGo = emptyScheduler.go();
  if (emptyGo.has_value())
    return fail("Group vazio não deve devolver PlayRequest");
  if (emptyScheduler.standbyIndex() != standbyBeforeEmpty)
    return fail("Group vazio não deve avançar a standby");
  if (emptyScheduler.selectedIndex() != 1)
    return fail("Group vazio não deve alterar a selecção");
  if (emptyScheduler.lastActionWasPlay())
    return fail("Group vazio não deve marcar play");

  auto childA = makeCue("child-a", "G1", "Filho A", "assets/demo/filho_a.wav");
  auto childB = makeCue("child-b", "G2", "Filho B", "assets/demo/filho_b.wav");
  if (childA.mediaPath.isEmpty() || childB.mediaPath.isEmpty())
    return fail("Os filhos Audio do grupo devem ter mediaPath");

  auto group = makeCue("group-ready", "G", "Grupo", {});
  group.type = "Group";
  group.childCueIds = { childA.id, childB.id };
  auto afterGroup = makeCue("after-group", "02", "Depois do grupo", "assets/demo/depois.wav");

  cuedeck::cues::CueScheduler readyScheduler;
  readyScheduler.setCues({ group, afterGroup, childA, childB });
  readyScheduler.selectByIndex(2);
  readyScheduler.armStandby(0);
  auto readyGo = readyScheduler.go();
  if (! readyGo.has_value() || readyGo->cueId != "group-ready" || readyGo->transition != "Manual")
    return fail("Group com filhos deveria devolver o grupo em Manual");
  if (readyScheduler.standbyIndex() != 1 || readyScheduler.standbyCue() == nullptr
      || readyScheduler.standbyCue()->id != "after-group")
    return fail("Group com filhos deveria avançar a standby para depois do grupo");
  if (readyScheduler.selectedIndex() != 2)
    return fail("Group go() não deve alterar a selecção");
  if (! readyScheduler.lastActionWasPlay())
    return fail("Group com filhos deveria marcar play");

  std::cout << "scheduler_group_ok\n";
  return 0;
}

#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>
#include <vector>

// Grupo no CueScheduler, sem AudioEngine.
// Group sem childCueIds: go() não devolve pedido e a standby fica.
// Group com filhos em Manual: go() devolve a cue do grupo (transição Manual) e avança uma posição.
// Group AutoFollow com filhos: go() devolve AutoFollow e a standby fica no grupo.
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

  auto followGroup = makeCue("group-follow", "GF", "Grupo segue", {});
  followGroup.type = "Group";
  followGroup.transition = "AutoFollow";
  followGroup.childCueIds = { childA.id, childB.id };
  auto afterFollow = makeCue("after-follow", "03", "Depois do segue", "assets/demo/segue.wav");

  cuedeck::cues::CueScheduler followScheduler;
  followScheduler.setCues({ followGroup, afterFollow, childA, childB });
  followScheduler.selectByIndex(2);
  followScheduler.armStandby(0);
  auto followGo = followScheduler.go();
  if (! followGo.has_value() || followGo->cueId != "group-follow" || followGo->transition != "AutoFollow")
    return fail("Group AutoFollow deveria devolver o grupo em AutoFollow");
  if (followScheduler.standbyIndex() != 0 || followScheduler.standbyCue() == nullptr
      || followScheduler.standbyCue()->id != "group-follow")
    return fail("Group AutoFollow não deve avançar a standby no go()");
  if (followScheduler.selectedIndex() != 2)
    return fail("Group AutoFollow não deve alterar a selecção");

  auto continueGroup = makeCue("group-continue", "GC", "Grupo continua", {});
  continueGroup.type = "Group";
  continueGroup.transition = "AutoContinue";
  continueGroup.childCueIds = { childA.id };
  auto afterContinue = makeCue("after-continue", "04", "Depois do continua", "assets/demo/continua.wav");
  cuedeck::cues::CueScheduler continueScheduler;
  continueScheduler.setCues({ continueGroup, afterContinue });
  continueScheduler.armStandby(0);
  auto continueGo = continueScheduler.go();
  if (! continueGo.has_value() || continueGo->transition != "Manual")
    return fail("Group AutoContinue continua a avançar como Manual");
  if (continueScheduler.standbyIndex() != 1)
    return fail("Group AutoContinue deveria avançar a standby no go()");

  // Sequential usa a mesma standby do paralelo: o encadeamento dos filhos fica no dispatcher.
  auto emptySequential = makeCue("group-seq-empty", "GS0", "Sequencial vazio", {});
  emptySequential.type = "Group";
  emptySequential.groupMode = "Sequential";
  auto afterSeqEmpty = makeCue("after-seq-empty", "05", "Depois do sequencial vazio", "assets/demo/a.wav");
  cuedeck::cues::CueScheduler emptySeqScheduler;
  emptySeqScheduler.setCues({ emptySequential, afterSeqEmpty });
  emptySeqScheduler.selectByIndex(1);
  emptySeqScheduler.armStandby(0);
  auto emptySeqGo = emptySeqScheduler.go();
  if (emptySeqGo.has_value())
    return fail("Group Sequential vazio não deve devolver PlayRequest");
  if (emptySeqScheduler.standbyIndex() != 0)
    return fail("Group Sequential vazio não deve avançar a standby");
  if (emptySeqScheduler.selectedIndex() != 1)
    return fail("Group Sequential vazio não deve alterar a selecção");

  auto seqGroup = makeCue("group-seq", "GS", "Grupo sequencial", {});
  seqGroup.type = "Group";
  seqGroup.groupMode = "Sequential";
  seqGroup.childCueIds = { childA.id, childB.id };
  auto afterSeq = makeCue("after-seq", "06", "Depois do sequencial", "assets/demo/depois_seq.wav");
  cuedeck::cues::CueScheduler seqScheduler;
  seqScheduler.setCues({ seqGroup, afterSeq, childA, childB });
  seqScheduler.selectByIndex(2);
  seqScheduler.armStandby(0);
  auto seqGo = seqScheduler.go();
  if (! seqGo.has_value() || seqGo->cueId != "group-seq" || seqGo->transition != "Manual")
    return fail("Group Sequential com filhos deveria devolver o grupo em Manual");
  if (seqScheduler.standbyIndex() != 1 || seqScheduler.standbyCue() == nullptr
      || seqScheduler.standbyCue()->id != "after-seq")
    return fail("Group Sequential com filhos deveria avançar a standby para depois do grupo");
  if (seqScheduler.selectedIndex() != 2)
    return fail("Group Sequential go() não deve alterar a selecção");

  std::cout << "scheduler_group_ok\n";
  return 0;
}

#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>

// Entrada: go() de Group avança sempre. Follow da cue *a seguir* ao grupo
// é tratado no CommandDispatcher (armar filhos).
static int fail(const char* msg)
{
  std::cerr << msg << "\n";
  return 1;
}

static cuedeck::persistence::CueDefinition makeAudio(const juce::String& id, const juce::String& number)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = number;
  cue.type = "Audio";
  cue.mediaPath = "x.wav";
  cue.transition = "Manual";
  cue.enabled = true;
  return cue;
}

static cuedeck::persistence::CueDefinition makeGroup(const juce::String& id,
                                                     const juce::String& number,
                                                     const juce::String& transition,
                                                     const std::vector<juce::String>& children)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = number;
  cue.type = "Group";
  cue.groupMode = "Parallel";
  cue.transition = transition;
  cue.childCueIds = children;
  cue.enabled = true;
  return cue;
}

int main()
{
  cuedeck::cues::CueScheduler scheduler;
  auto child = makeAudio("child-a", "C1");
  auto after = makeAudio("after", "02");
  after.transition = "AutoFollow";

  auto readyGroup = makeGroup("group-ready", "G1", "Manual", { "child-a" });
  scheduler.setCues({ readyGroup, child, after });
  auto readyGo = scheduler.go();
  if (! readyGo.has_value() || readyGo->cueId != "group-ready")
    return fail("Group Manual deveria disparar o grupo");
  if (readyGo->transition != "Manual")
    return fail("Group go() devolve transition Manual (entrada resolve-se à frente)");
  if (scheduler.standbyIndex() != 1)
    return fail("Group deve avançar a standby no go()");

  auto followGroup = makeGroup("group-follow", "G2", "AutoFollow", { "child-a" });
  scheduler.setCues({ followGroup, child, after });
  scheduler.armStandby(0); // setCues pode preservar standby por id do teste anterior
  auto followGo = scheduler.go();
  if (! followGo.has_value() || followGo->cueId != "group-follow")
    return fail("Group com entrada Follow deveria disparar");
  // Já não fica parado no grupo — a entrada Follow da *seguinte* arma no dispatcher.
  if (scheduler.standbyIndex() != 1)
    return fail("Group (qualquer entrada) avança a standby no go()");

  std::cout << "scheduler_group_test OK\n";
  return 0;
}

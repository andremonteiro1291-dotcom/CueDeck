#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <cmath>
#include <iostream>

// Entrada: o go() avança sempre a standby. Continue/Follow da *próxima*
// resolvem-se no CommandDispatcher (não no scheduler).
static int fail(const char* msg)
{
  std::cerr << msg << "\n";
  return 1;
}

static cuedeck::persistence::CueDefinition makeWait(const juce::String& id,
                                                    const juce::String& number,
                                                    double durationSec,
                                                    const juce::String& transition)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = number;
  cue.type = "Wait";
  cue.durationSec = durationSec;
  cue.transition = transition;
  cue.enabled = true;
  return cue;
}

int main()
{
  cuedeck::cues::CueScheduler scheduler;

  auto manual = makeWait("wait-manual", "W1", 1.0, "Manual");
  auto next = makeWait("wait-next", "W2", 1.0, "Manual");
  next.type = "Audio";
  next.mediaPath = "x.wav";
  scheduler.setCues({ manual, next });

  auto manualGo = scheduler.go();
  if (! manualGo.has_value() || manualGo->transition != "Manual")
    return fail("Wait Manual deveria devolver PlayRequest Manual");
  if (scheduler.standbyIndex() != 1)
    return fail("Wait deve avançar a standby (entrada da próxima decide Continue/Follow)");

  scheduler.setCues({ makeWait("wait-follow", "W1", 2.0, "AutoFollow"), next });
  auto followGo = scheduler.go();
  if (! followGo.has_value())
    return fail("Wait com entrada Follow deveria devolver PlayRequest");
  // A entrada Follow nesta Wait afecta como *ela* foi armada, não se o go avança.
  if (scheduler.standbyIndex() != 1)
    return fail("Wait (qualquer entrada) avança a standby no go()");

  // TIME na *próxima*: o scheduler só avança a standby; o atraso é do dispatcher.
  auto timed = next;
  timed.id = "audio-time";
  timed.transition = "Time";
  timed.entryDelaySec = 2.5;
  scheduler.setCues({ makeWait("wait-before-time", "W1", 1.0, "Manual"), timed });
  auto beforeTime = scheduler.go();
  if (! beforeTime.has_value())
    return fail("GO antes de TIME deveria devolver PlayRequest");
  if (scheduler.standbyIndex() != 1)
    return fail("Após GO, standby deve ser a cue TIME (dispatcher arma o atraso)");
  if (scheduler.standbyCue() == nullptr
      || ! scheduler.standbyCue()->transition.equalsIgnoreCase("Time")
      || std::abs(scheduler.standbyCue()->entryDelaySec - 2.5) > 1.0e-9)
    return fail("Standby TIME deve preservar transition + entryDelaySec");

  std::cout << "scheduler_wait_test OK\n";
  return 0;
}

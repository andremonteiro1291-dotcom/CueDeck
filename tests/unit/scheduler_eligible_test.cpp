#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>
#include <vector>

namespace
{
int fail(const char* message)
{
  std::cerr << message << '\n';
  return 1;
}

cuedeck::persistence::CueDefinition makeCue(const char* id,
                                            const char* number,
                                            bool enabled = true)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = id;
  cue.type = "Audio";
  cue.mediaPath = "assets/demo/a.wav";
  cue.transition = "Manual";
  cue.enabled = enabled;
  cue.busSends.push_back({ "bus.pa", 0.0 });
  return cue;
}
}

int main()
{
  std::vector<cuedeck::persistence::CueDefinition> cues;
  cues.push_back(makeCue("a", "1", true));
  cues.push_back(makeCue("b", "2", false));
  cues.push_back(makeCue("c", "3", true));
  cues.push_back(makeCue("d", "4", false));
  cues.push_back(makeCue("e", "5", true));

  cuedeck::cues::CueScheduler scheduler;
  scheduler.setCues(cues);
  scheduler.armStandby(0);

  if (scheduler.nextEligibleStandby(0) != 2)
    return fail("next_from_0");
  if (scheduler.nextEligibleStandby(2) != 4)
    return fail("next_from_2");
  if (scheduler.nextEligibleStandby(4) != -1)
    return fail("next_from_last");
  if (scheduler.previousEligibleStandby(4) != 2)
    return fail("prev_from_4");
  if (scheduler.previousEligibleStandby(2) != 0)
    return fail("prev_from_2");
  if (scheduler.previousEligibleStandby(0) != -1)
    return fail("prev_from_first");

  // nudge salta desactivadas.
  scheduler.armStandby(0);
  scheduler.nudgeStandby(1);
  if (scheduler.standbyIndex() != 2)
    return fail("nudge_forward_skips_disabled");
  scheduler.nudgeStandby(1);
  if (scheduler.standbyIndex() != 4)
    return fail("nudge_forward_to_last");
  scheduler.nudgeStandby(1);
  if (scheduler.standbyIndex() != 4)
    return fail("nudge_forward_no_wrap");
  scheduler.nudgeStandby(-1);
  if (scheduler.standbyIndex() != 2)
    return fail("nudge_back_skips_disabled");

  // GO em standby desactivada: salta para a seguinte activa.
  scheduler.armStandby(1); // b desactivada
  auto played = scheduler.go();
  if (! played.has_value() || played->cueId != "c")
    return fail("go_skips_disabled_standby");
  if (scheduler.standbyIndex() != 4)
    return fail("go_advances_to_next_eligible");

  // Só desactivadas restantes → GO recusa.
  {
    std::vector<cuedeck::persistence::CueDefinition> onlyOff;
    onlyOff.push_back(makeCue("x", "9", false));
    onlyOff.push_back(makeCue("y", "10", false));
    cuedeck::cues::CueScheduler blocked;
    blocked.setCues(onlyOff);
    blocked.armStandby(0);
    if (blocked.ensureStandbyEligible())
      return fail("ensure_should_fail_when_all_disabled");
    if (blocked.go().has_value())
      return fail("go_should_refuse_all_disabled");
  }

  std::cout << "scheduler_eligible_ok\n";
  return 0;
}

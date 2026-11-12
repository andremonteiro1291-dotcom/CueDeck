#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>
#include <vector>

// Wait no CueScheduler, sem AudioEngine.
// durationSec < 0: não avança. Manual e AutoContinue avançam.
// AutoFollow não avança (o motor conta as amostras).

namespace
{
int fail(const char* message)
{
  std::cerr << message << '\n';
  return 1;
}

cuedeck::persistence::CueDefinition makeWait(const char* id,
                                             const char* number,
                                             double durationSec,
                                             const juce::String& transition)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = "Espera";
  cue.type = "Wait";
  cue.durationSec = durationSec;
  cue.transition = transition;
  return cue;
}

cuedeck::persistence::CueDefinition makeAudio(const char* id, const char* number)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = "Audio";
  cue.type = "Audio";
  cue.mediaPath = "assets/demo/a.wav";
  cue.transition = "Manual";
  cue.busSends.push_back({ "bus.pa", 0.0 });
  return cue;
}
}

int main()
{
  auto negative = makeWait("wait-neg", "W0", -1.0, "Manual");
  auto afterNeg = makeAudio("after-neg", "01");
  cuedeck::cues::CueScheduler negScheduler;
  negScheduler.setCues({ negative, afterNeg });
  negScheduler.armStandby(0);
  if (negScheduler.go().has_value())
    return fail("Wait negativa não deve devolver PlayRequest");
  if (negScheduler.standbyIndex() != 0)
    return fail("Wait negativa não deve avançar a standby");

  auto manual = makeWait("wait-manual", "W1", 2.0, "Manual");
  auto afterManual = makeAudio("after-manual", "02");
  cuedeck::cues::CueScheduler manualScheduler;
  manualScheduler.setCues({ manual, afterManual });
  manualScheduler.armStandby(0);
  auto manualGo = manualScheduler.go();
  if (! manualGo.has_value() || manualGo->transition != "Manual")
    return fail("Wait Manual deveria devolver PlayRequest Manual");
  if (manualScheduler.standbyIndex() != 1)
    return fail("Wait Manual deveria avançar a standby");

  auto follow = makeWait("wait-follow", "W2", 2.0, "AutoFollow");
  auto afterFollow = makeAudio("after-follow", "03");
  cuedeck::cues::CueScheduler followScheduler;
  followScheduler.setCues({ follow, afterFollow });
  followScheduler.armStandby(0);
  auto followGo = followScheduler.go();
  if (! followGo.has_value() || followGo->transition != "AutoFollow")
    return fail("Wait AutoFollow deveria devolver PlayRequest AutoFollow");
  if (followScheduler.standbyIndex() != 0)
    return fail("Wait AutoFollow não deve avançar a standby no go()");

  auto zeroFollow = makeWait("wait-zero", "W3", 0.0, "AutoFollow");
  auto afterZero = makeAudio("after-zero", "04");
  cuedeck::cues::CueScheduler zeroScheduler;
  zeroScheduler.setCues({ zeroFollow, afterZero });
  zeroScheduler.armStandby(0);
  auto zeroGo = zeroScheduler.go();
  if (! zeroGo.has_value())
    return fail("Wait 0 AutoFollow deveria devolver PlayRequest");
  if (zeroScheduler.standbyIndex() != 0)
    return fail("Wait 0 AutoFollow também deixa a standby no motor");

  return 0;
}

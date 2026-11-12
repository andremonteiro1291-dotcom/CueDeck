#include "control/MidiLoopGuard.h"

#include <cmath>

namespace cuedeck::control
{
void MidiLoopGuard::rememberOutbound(const juce::MidiMessage& message, double hostTimeSec) noexcept
{
  Entry e;
  e.timeSec = hostTimeSec;
  if (message.isNoteOnOrOff())
  {
    e.type = 1;
    e.number = message.getNoteNumber();
    e.channel = message.getChannel();
  }
  else if (message.isController())
  {
    e.type = 2;
    e.number = message.getControllerNumber();
    e.channel = message.getChannel();
  }
  else
  {
    return;
  }

  recent[(size_t) write] = e;
  write = (write + 1) % (int) recent.size();
}

bool MidiLoopGuard::isLikelyEcho(const juce::MidiMessage& message, double hostTimeSec) const noexcept
{
  int type = 0;
  int number = -1;
  int channel = 0;
  if (message.isNoteOnOrOff())
  {
    type = 1;
    number = message.getNoteNumber();
    channel = message.getChannel();
  }
  else if (message.isController())
  {
    type = 2;
    number = message.getControllerNumber();
    channel = message.getChannel();
  }
  else
  {
    return false;
  }

  for (const auto& e : recent)
  {
    if (e.type != type || e.number != number || e.channel != channel || e.timeSec < 0.0)
      continue;
    if (std::abs(hostTimeSec - e.timeSec) <= kWindowSec)
      return true;
  }
  return false;
}
}

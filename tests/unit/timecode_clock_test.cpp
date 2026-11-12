#include "control/TimecodeClock.h"

#include <iostream>
#include <string>

int main()
{
  cuedeck::control::TimecodeClock clock(25);
  if (clock.isLocked() || clock.frameRate() != 25)
  {
    std::cerr << "estado inicial inesperado\n";
    return 1;
  }
  if (clock.getDisplayString() != "00:00:00:00")
  {
    std::cerr << "display inicial: " << clock.getDisplayString() << "\n";
    return 1;
  }

  clock.setRunning(true);
  clock.tick(1.0); // 25 frames @ 25 fps → 00:00:01:00
  if (clock.getDisplayString() != "00:00:01:00")
  {
    std::cerr << "tick 1s falhou: " << clock.getDisplayString() << "\n";
    return 1;
  }
  if (clock.isLocked())
  {
    std::cerr << "tick interno não deve LOCK\n";
    return 1;
  }

  cuedeck::sync::TimecodeFrame frame;
  frame.hours = 1;
  frame.minutes = 2;
  frame.seconds = 3;
  frame.frames = 4;
  frame.frameRate = 25;
  clock.setFromLtcFrame(frame);
  if (! clock.isLocked() || clock.getDisplayString() != "01:02:03:04")
  {
    std::cerr << "setFromLtcFrame falhou\n";
    return 1;
  }
  clock.clearLock();
  if (clock.isLocked())
  {
    std::cerr << "clearLock falhou\n";
    return 1;
  }

  std::cout << "timecode_clock_ok\n";
  return 0;
}

#include "control/TimecodeClock.h"

#include <cmath>
#include <cstdio>

namespace cuedeck::control
{
TimecodeClock::TimecodeClock(int frameRate)
{
  position = {};
  position.frameRate = cuedeck::sync::isSupportedFrameRate(frameRate) ? frameRate : 25;
  subframe = 0.0;
  running = false;
  lock = TimecodeLockState::Unlocked;
}

void TimecodeClock::reset()
{
  const int rate = position.frameRate > 0 ? position.frameRate : 25;
  position = {};
  position.frameRate = rate;
  subframe = 0.0;
  running = false;
  lock = TimecodeLockState::Unlocked;
}

void TimecodeClock::setRunning(bool shouldRun) noexcept
{
  running = shouldRun;
}

void TimecodeClock::tick(double deltaSec)
{
  if (! running || deltaSec <= 0.0)
    return;

  const double fps = (double) position.frameRate;
  if (fps <= 0.0)
    return;

  subframe += deltaSec * fps;
  const int whole = (int) std::floor(subframe);
  if (whole <= 0)
    return;

  subframe -= (double) whole;
  position.frames += whole;
  normalise();
}

void TimecodeClock::setFromLtcFrame(const cuedeck::sync::TimecodeFrame& frame)
{
  position = frame;
  if (! cuedeck::sync::isSupportedFrameRate(position.frameRate))
    position.frameRate = 25;

  const int maxF = cuedeck::sync::maxFrameIndex(position.frameRate);
  if (maxF >= 0 && position.frames > maxF)
    position.frames = maxF;
  if (position.frames < 0)
    position.frames = 0;

  subframe = 0.0;
  lock = TimecodeLockState::Locked;
}

void TimecodeClock::clearLock() noexcept
{
  lock = TimecodeLockState::Unlocked;
}

std::string TimecodeClock::getDisplayString() const
{
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d:%02d",
                position.hours, position.minutes, position.seconds, position.frames);
  return std::string(buf);
}

void TimecodeClock::normalise()
{
  const int maxF = cuedeck::sync::maxFrameIndex(position.frameRate);
  const int framesPerSecond = maxF >= 0 ? (maxF + 1) : 25;

  while (position.frames >= framesPerSecond)
  {
    position.frames -= framesPerSecond;
    ++position.seconds;
  }
  while (position.seconds >= 60)
  {
    position.seconds -= 60;
    ++position.minutes;
  }
  while (position.minutes >= 60)
  {
    position.minutes -= 60;
    ++position.hours;
  }
  if (position.hours >= 24)
    position.hours %= 24;
}
}

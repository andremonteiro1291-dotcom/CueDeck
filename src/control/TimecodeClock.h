#pragma once

#include "sync/LtcRoundTrip.h"

#include <string>

namespace cuedeck::control
{
enum class TimecodeLockState
{
  Unlocked,
  Locked
};

/**
 * Relógio de timecode interno (25 fps por defeito).
 * Pode sincronizar a partir de um frame LTC decodificado (fixture).
 */
class TimecodeClock
{
public:
  explicit TimecodeClock(int frameRate = 25);

  void reset();
  void setRunning(bool shouldRun) noexcept;
  bool isRunning() const noexcept { return running; }

  /** Avança o TC interno com base no tempo decorrido (segundos). */
  void tick(double deltaSec);

  /** Actualiza posição a partir de LTC e passa a Locked. */
  void setFromLtcFrame(const cuedeck::sync::TimecodeFrame& frame);

  void clearLock() noexcept;
  TimecodeLockState lockState() const noexcept { return lock; }
  bool isLocked() const noexcept { return lock == TimecodeLockState::Locked; }

  const cuedeck::sync::TimecodeFrame& current() const noexcept { return position; }
  int frameRate() const noexcept { return position.frameRate; }

  /** Formato HH:MM:SS:FF com zero-padding. */
  std::string getDisplayString() const;

private:
  void normalise();

  cuedeck::sync::TimecodeFrame position;
  double subframe = 0.0;
  bool running = false;
  TimecodeLockState lock = TimecodeLockState::Unlocked;
};
}

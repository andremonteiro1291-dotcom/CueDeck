#include "audio/AsrcOccupancyController.h"

#include <algorithm>
#include <cmath>

namespace cuedeck::audio
{
void AsrcOccupancyController::configure(int fifoCapacityFrames, int maxCorrectionFramesPerBlock) noexcept
{
  capacity = std::max(0, fifoCapacityFrames);
  maxCorrection = std::max(0, maxCorrectionFramesPerBlock);
}

void AsrcOccupancyController::resetCounters() noexcept
{
  skipped = 0;
  inserted = 0;
}

int AsrcOccupancyController::recommendCorrection(int readyFrames, int framesNeeded) noexcept
{
  if (capacity <= 0 || framesNeeded <= 0 || maxCorrection <= 0)
    return 0;

  const int target = capacity / 2;
  const int error = readyFrames - target;
  // Ganho baixo: 1 frame de correcção por ~1/8 da capacidade de erro.
  const int threshold = std::max(1, capacity / 8);
  if (std::abs(error) < threshold)
    return 0;

  // error > 0 (FIFO alto) → saltar (negativo). error < 0 (FIFO baixo) → inserir (positivo).
  int correction = -(error / threshold);
  if (correction > maxCorrection)
    correction = maxCorrection;
  if (correction < -maxCorrection)
    correction = -maxCorrection;

  // Não pedir saltos que deixem o bloco sem dados suficientes.
  if (correction < 0)
  {
    const int maxSkip = std::max(0, readyFrames - framesNeeded);
    if (-correction > maxSkip)
      correction = -maxSkip;
    skipped += -correction;
  }
  else if (correction > 0)
  {
    inserted += correction;
  }

  return correction;
}
}

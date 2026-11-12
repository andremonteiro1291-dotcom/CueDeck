#include "audio/AsrcOccupancyController.h"

#include <iostream>

int main()
{
  cuedeck::audio::AsrcOccupancyController ctl;
  ctl.configure(8192, 2);

  // Meio-cheio: sem correcção.
  if (ctl.recommendCorrection(4096, 256) != 0)
  {
    std::cerr << "Esperava 0 no meio-cheio\n";
    return 1;
  }

  // Muito cheio: saltar (negativo), limitado a 2.
  const int high = ctl.recommendCorrection(7500, 256);
  if (high >= 0 || high < -2)
  {
    std::cerr << "Correcção alta inesperada: " << high << "\n";
    return 1;
  }

  // Muito vazio: inserir (positivo), limitado a 2.
  const int low = ctl.recommendCorrection(500, 256);
  if (low <= 0 || low > 2)
  {
    std::cerr << "Correcção baixa inesperada: " << low << "\n";
    return 1;
  }

  if (ctl.totalSkippedFrames() <= 0 || ctl.totalInsertedFrames() <= 0)
  {
    std::cerr << "Contadores não avançaram\n";
    return 1;
  }

  std::cout << "asrc_occupancy_ok skip=" << ctl.totalSkippedFrames()
            << " insert=" << ctl.totalInsertedFrames() << "\n";
  return 0;
}

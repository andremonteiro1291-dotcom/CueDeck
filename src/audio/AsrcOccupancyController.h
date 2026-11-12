#pragma once

#include <cstdint>

namespace cuedeck::audio
{
/** Controlador P simples sobre a ocupação do FIFO (alvo: meio-cheio).
    Não faz o resampling: só recomenda quantas amostras saltar ou repetir
    neste bloco, com um tecto por bloco. Sem ASRC de qualidade ainda. */
class AsrcOccupancyController
{
public:
  void configure(int fifoCapacityFrames, int maxCorrectionFramesPerBlock) noexcept;

  /** Devolve correcção pedida: negativo = saltar frames no consumo;
      positivo = repetir o último frame (preencher). */
  int recommendCorrection(int readyFrames, int framesNeeded) noexcept;

  std::int64_t totalSkippedFrames() const noexcept { return skipped; }
  std::int64_t totalInsertedFrames() const noexcept { return inserted; }
  void resetCounters() noexcept;

private:
  int capacity = 0;
  int maxCorrection = 1;
  std::int64_t skipped = 0;
  std::int64_t inserted = 0;
};
}

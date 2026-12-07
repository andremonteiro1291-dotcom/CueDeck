#include "audio/AsrcLinearResampler.h"

#include <cmath>
#include <iostream>
#include <vector>

int main()
{
  // Identidade 4→4
  const float inId[] = { 0.f, 0.f, 1.f, 1.f, 2.f, 2.f, 3.f, 3.f };
  float outId[8] {};
  if (! cuedeck::audio::resampleLinearStereo(inId, 4, outId, 4))
    return 1;
  for (int i = 0; i < 8; ++i)
  {
    if (std::abs(outId[i] - inId[i]) > 1.0e-6f)
    {
      std::cerr << "Identidade falhou em " << i << "\n";
      return 1;
    }
  }

  // 2→3: extremos iguais, meio interpolado
  const float inUp[] = { 0.f, 0.f, 2.f, 2.f };
  float outUp[6] {};
  if (! cuedeck::audio::resampleLinearStereo(inUp, 2, outUp, 3))
    return 1;
  if (std::abs(outUp[0]) > 1.0e-6f || std::abs(outUp[4] - 2.f) > 1.0e-6f)
  {
    std::cerr << "Extremos do upsample incorrectos\n";
    return 1;
  }
  if (std::abs(outUp[2] - 1.f) > 1.0e-5f)
  {
    std::cerr << "Meio do upsample incorrecto: " << outUp[2] << "\n";
    return 1;
  }

  // 3→2: extremos
  const float inDown[] = { 0.f, 0.f, 1.f, 1.f, 2.f, 2.f };
  float outDown[4] {};
  if (! cuedeck::audio::resampleLinearStereo(inDown, 3, outDown, 2))
    return 1;
  if (std::abs(outDown[0]) > 1.0e-6f || std::abs(outDown[2] - 2.f) > 1.0e-6f)
  {
    std::cerr << "Downsample extremos incorrectos\n";
    return 1;
  }

  // Multi-canal (4 ch): identidade 2→2
  const float inMc[] = { 0.f, 1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f };
  float outMc[8] {};
  if (! cuedeck::audio::resampleLinearInterleaved(inMc, 2, outMc, 2, 4))
    return 1;
  for (int i = 0; i < 8; ++i)
    if (std::abs(outMc[i] - inMc[i]) > 1.0e-6f)
    {
      std::cerr << "Multi-canal identidade falhou\n";
      return 1;
    }

  std::cout << "asrc_linear_ok\n";
  return 0;
}

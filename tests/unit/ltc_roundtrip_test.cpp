#include "sync/LtcRoundTrip.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

int main()
{
  cuedeck::sync::TimecodeFrame tc { 1, 2, 18, 12, 25 };
  std::string error;
  if (! cuedeck::sync::ltcRoundTripOk(tc, error))
  {
    std::cerr << "LTC round-trip falhou: " << error << "\n";
    return EXIT_FAILURE;
  }

  // Frame corrompido deve falhar
  auto bits = cuedeck::sync::encodeLtcFrame(tc);
  bits[70] = (std::uint8_t) (1 - bits[70]);
  cuedeck::sync::TimecodeFrame decoded;
  if (cuedeck::sync::decodeLtcFrame(bits, decoded, error))
  {
    std::cerr << "LTC deveria rejeitar sync inválido\n";
    return EXIT_FAILURE;
  }

  const auto audio = cuedeck::sync::renderLtcAudioFrame(tc, 48000, 0.5f);
  if (audio.size() < 80 * 2)
  {
    std::cerr << "renderLtcAudioFrame demasiado curto\n";
    return EXIT_FAILURE;
  }
  float peak = 0.0f;
  for (float s : audio)
    peak = (std::max)(peak, std::abs(s));
  if (peak < 0.4f || peak > 0.51f)
  {
    std::cerr << "amplitude LTC OUT inesperada: " << peak << "\n";
    return EXIT_FAILURE;
  }

  std::cout << "ltc_roundtrip_ok\n";
  return EXIT_SUCCESS;
}

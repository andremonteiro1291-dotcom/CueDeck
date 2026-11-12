#include "sync/LtcRoundTrip.h"

#include <cstdlib>
#include <iostream>

int main()
{
  const int rates[] = { 24, 25, 30 };
  for (int rate : rates)
  {
    if (! cuedeck::sync::isSupportedFrameRate(rate))
    {
      std::cerr << "Taxa deveria ser suportada: " << rate << "\n";
      return EXIT_FAILURE;
    }

    const int maxF = cuedeck::sync::maxFrameIndex(rate);
    cuedeck::sync::TimecodeFrame tc { 10, 11, 12, maxF, rate };
    std::string error;
    if (! cuedeck::sync::ltcRoundTripOk(tc, error))
    {
      std::cerr << "Round-trip falhou a " << rate << " fps: " << error << "\n";
      return EXIT_FAILURE;
    }

    // Confirma que o código de taxa sobrevive ao decode.
    const auto bits = cuedeck::sync::encodeLtcFrame(tc);
    cuedeck::sync::TimecodeFrame decoded;
    if (! cuedeck::sync::decodeLtcFrame(bits, decoded, error) || decoded.frameRate != rate)
    {
      std::cerr << "Decode de taxa falhou para " << rate << " fps\n";
      return EXIT_FAILURE;
    }
  }

  if (cuedeck::sync::isSupportedFrameRate(29) || cuedeck::sync::isSupportedFrameRate(2997))
  {
    std::cerr << "29.97 / 29 não devem passar como taxa fixture\n";
    return EXIT_FAILURE;
  }

  // Frame rate code inválido (bits 30–31 = 3) deve falhar.
  cuedeck::sync::TimecodeFrame ok { 0, 0, 0, 0, 25 };
  auto bad = cuedeck::sync::encodeLtcFrame(ok);
  bad[30] = 1;
  bad[31] = 1;
  cuedeck::sync::TimecodeFrame decoded;
  std::string error;
  if (cuedeck::sync::decodeLtcFrame(bad, decoded, error))
  {
    std::cerr << "Decode deveria rejeitar código de taxa 3\n";
    return EXIT_FAILURE;
  }

  std::cout << "ltc_rates_ok\n";
  return EXIT_SUCCESS;
}

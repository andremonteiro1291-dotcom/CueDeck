#include "sync/LtcRoundTrip.h"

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

  std::cout << "ltc_roundtrip_ok\n";
  return EXIT_SUCCESS;
}

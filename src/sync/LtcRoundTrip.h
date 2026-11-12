#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace cuedeck::sync
{
struct TimecodeFrame
{
  int hours = 0;
  int minutes = 0;
  int seconds = 0;
  int frames = 0;
  int frameRate = 25;
};

/** Codifica um frame LTC lógico num payload de 80 bits (fixture CueDeck M0). */
std::vector<std::uint8_t> encodeLtcFrame(const TimecodeFrame& tc);

/** Decodifica o payload; devolve false se sync bits inválidos. */
bool decodeLtcFrame(const std::vector<std::uint8_t>& bits, TimecodeFrame& out, std::string& error);

/** Encode → decode e compara. */
bool ltcRoundTripOk(const TimecodeFrame& tc, std::string& error);
}

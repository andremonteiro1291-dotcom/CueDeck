#include "sync/LtcRoundTrip.h"

namespace cuedeck::sync
{
namespace
{
constexpr std::uint8_t kSyncPattern[16] = {
  0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1
};

void writeBits(std::vector<std::uint8_t>& bits, int value, int width)
{
  for (int i = 0; i < width; ++i)
    bits.push_back((std::uint8_t) ((value >> i) & 1));
}

int readBits(const std::vector<std::uint8_t>& bits, int offset, int width)
{
  int v = 0;
  for (int i = 0; i < width; ++i)
    v |= (bits[(size_t) (offset + i)] & 1) << i;
  return v;
}
}

std::vector<std::uint8_t> encodeLtcFrame(const TimecodeFrame& tc)
{
  // Layout fixture M0: 64 bits de dados + 16 bits de sync (estilo LTC).
  std::vector<std::uint8_t> bits;
  bits.reserve(80);

  writeBits(bits, tc.frames % 10, 4);
  writeBits(bits, (tc.frames / 10) % 4, 2);
  writeBits(bits, 0, 2); // user
  writeBits(bits, tc.seconds % 10, 4);
  writeBits(bits, (tc.seconds / 10) % 6, 3);
  writeBits(bits, 0, 1);
  writeBits(bits, tc.minutes % 10, 4);
  writeBits(bits, (tc.minutes / 10) % 6, 3);
  writeBits(bits, 0, 1);
  writeBits(bits, tc.hours % 10, 4);
  writeBits(bits, (tc.hours / 10) % 3, 2);
  writeBits(bits, tc.frameRate == 25 ? 1 : 0, 1);
  writeBits(bits, 0, 1);

  // Preenche até 64 bits de dados antes da sync word.
  while (bits.size() < 64)
    bits.push_back(0);

  for (auto b : kSyncPattern)
    bits.push_back(b);

  bits.resize(80, 0);
  return bits;
}

bool decodeLtcFrame(const std::vector<std::uint8_t>& bits, TimecodeFrame& out, std::string& error)
{
  if (bits.size() != 80)
  {
    error = "Frame LTC deve ter 80 bits.";
    return false;
  }

  for (int i = 0; i < 16; ++i)
  {
    if (bits[(size_t) (64 + i)] != kSyncPattern[i])
    {
      error = "Sync word LTC inválida.";
      return false;
    }
  }

  out.frames = readBits(bits, 0, 4) + 10 * readBits(bits, 4, 2);
  out.seconds = readBits(bits, 8, 4) + 10 * readBits(bits, 12, 3);
  out.minutes = readBits(bits, 16, 4) + 10 * readBits(bits, 20, 3);
  out.hours = readBits(bits, 24, 4) + 10 * readBits(bits, 28, 2);
  out.frameRate = readBits(bits, 30, 1) ? 25 : 30;
  return true;
}

bool ltcRoundTripOk(const TimecodeFrame& tc, std::string& error)
{
  const auto bits = encodeLtcFrame(tc);
  TimecodeFrame decoded;
  if (! decodeLtcFrame(bits, decoded, error))
    return false;

  if (decoded.hours != tc.hours || decoded.minutes != tc.minutes
      || decoded.seconds != tc.seconds || decoded.frames != tc.frames)
  {
    error = "Round-trip LTC divergente.";
    return false;
  }
  return true;
}
}

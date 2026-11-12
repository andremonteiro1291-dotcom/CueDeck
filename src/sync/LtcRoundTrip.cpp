#include "sync/LtcRoundTrip.h"

#include <algorithm>
#include <cmath>

namespace
{
std::string utf8(const char8_t* text)
{
  return std::string(reinterpret_cast<const char*>(text));
}
}

namespace cuedeck::sync
{
namespace
{
constexpr std::uint8_t kSyncPattern[16] = {
  0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1
};

// Fixture: 2 bits em [30,31] — 0=24, 1=25, 2=30 (não é SMPTE binário; é honestamente CueDeck).
int encodeRateCode(int frameRate) noexcept
{
  switch (frameRate)
  {
    case 24: return 0;
    case 25: return 1;
    case 30: return 2;
    default: return -1;
  }
}

int decodeRateCode(int code) noexcept
{
  switch (code)
  {
    case 0: return 24;
    case 1: return 25;
    case 2: return 30;
    default: return -1;
  }
}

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

bool isSupportedFrameRate(int frameRate) noexcept
{
  return encodeRateCode(frameRate) >= 0;
}

int maxFrameIndex(int frameRate) noexcept
{
  switch (frameRate)
  {
    case 24: return 23;
    case 25: return 24;
    case 30: return 29;
    default: return -1;
  }
}

std::vector<std::uint8_t> encodeLtcFrame(const TimecodeFrame& tc)
{
  // Layout fixture: 64 bits de dados + 16 bits de sync (estilo LTC).
  std::vector<std::uint8_t> bits;
  bits.reserve(80);

  const int rateCode = encodeRateCode(tc.frameRate);
  const int safeRateCode = rateCode >= 0 ? rateCode : 1; // fallback interno 25 se inválido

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
  writeBits(bits, safeRateCode, 2); // taxa 24/25/30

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
      error = utf8(u8"Sync word LTC inválida.");
      return false;
    }
  }

  const int rate = decodeRateCode(readBits(bits, 30, 2));
  if (rate < 0)
  {
    error = utf8(u8"Taxa de frames LTC não suportada.");
    return false;
  }

  out.frames = readBits(bits, 0, 4) + 10 * readBits(bits, 4, 2);
  out.seconds = readBits(bits, 8, 4) + 10 * readBits(bits, 12, 3);
  out.minutes = readBits(bits, 16, 4) + 10 * readBits(bits, 20, 3);
  out.hours = readBits(bits, 24, 4) + 10 * readBits(bits, 28, 2);
  out.frameRate = rate;
  return true;
}

bool ltcRoundTripOk(const TimecodeFrame& tc, std::string& error)
{
  if (! isSupportedFrameRate(tc.frameRate))
  {
    error = utf8(u8"Taxa de frames não suportada no fixture.");
    return false;
  }

  const int maxF = maxFrameIndex(tc.frameRate);
  if (tc.frames < 0 || tc.frames > maxF)
  {
    error = utf8(u8"Índice de frame fora do intervalo da taxa.");
    return false;
  }

  const auto bits = encodeLtcFrame(tc);
  TimecodeFrame decoded;
  if (! decodeLtcFrame(bits, decoded, error))
    return false;

  if (decoded.hours != tc.hours || decoded.minutes != tc.minutes
      || decoded.seconds != tc.seconds || decoded.frames != tc.frames
      || decoded.frameRate != tc.frameRate)
  {
    error = "Round-trip LTC divergente.";
    return false;
  }
  return true;
}

std::vector<float> renderLtcAudioFrame(const TimecodeFrame& tc, int sampleRate, float amplitude)
{
  std::vector<float> out;
  if (! isSupportedFrameRate(tc.frameRate) || sampleRate <= 0 || amplitude <= 0.0f)
    return out;

  const auto bits = encodeLtcFrame(tc);
  if (bits.size() != 80)
    return out;

  const double samplesPerBit = (double) sampleRate / ((double) tc.frameRate * 80.0);
  if (samplesPerBit < 2.0)
    return out;

  float polarity = 1.0f;
  out.reserve((size_t) std::lround((double) sampleRate / (double) tc.frameRate) + 16);

  for (const auto bit : bits)
  {
    const int n = (std::max)(2, (int) std::lround(samplesPerBit));
    const int half = n / 2;
    if (bit != 0)
    {
      for (int i = 0; i < half; ++i)
        out.push_back(polarity * amplitude);
      polarity = -polarity;
      for (int i = half; i < n; ++i)
        out.push_back(polarity * amplitude);
      polarity = -polarity;
    }
    else
    {
      for (int i = 0; i < n; ++i)
        out.push_back(polarity * amplitude);
      polarity = -polarity;
    }
  }
  return out;
}
}

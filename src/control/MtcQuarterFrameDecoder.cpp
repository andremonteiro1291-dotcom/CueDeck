#include "control/MtcQuarterFrameDecoder.h"
#include "app/Utf8.h"

#include <cstdio>

namespace cuedeck::control
{
void MtcQuarterFrameDecoder::reset() noexcept
{
  for (int i = 0; i < 8; ++i)
  {
    nibbles[i] = 0;
    seen[i] = false;
  }
  pieces = 0;
  hasLast = false;
  last = {};
}

namespace
{
int frameRateFromMtcHourByte(int hoursByte) noexcept
{
  const int rateCode = (hoursByte >> 5) & 0x3;
  switch (rateCode)
  {
    case 0: return 24;
    case 1: return 25;
    case 2: return 30;
    case 3: return 30;
    default: return 25;
  }
}
}

std::optional<cuedeck::sync::TimecodeFrame> MtcQuarterFrameDecoder::handleMessage(
  const juce::MidiMessage& message)
{
  const auto* raw = message.getRawData();
  const int size = message.getRawDataSize();
  if (raw == nullptr || size < 2)
    return std::nullopt;

  // Full Frame: F0 7F dd 01 01 hr mn sc fr F7
  if ((juce::uint8) raw[0] == 0xF0 && size >= 10
      && (juce::uint8) raw[1] == 0x7F
      && (juce::uint8) raw[3] == 0x01
      && (juce::uint8) raw[4] == 0x01
      && (juce::uint8) raw[size - 1] == 0xF7)
  {
    cuedeck::sync::TimecodeFrame tc;
    const int hr = (int) raw[5];
    tc.hours = hr & 0x1F;
    tc.minutes = (int) raw[6] & 0x3F;
    tc.seconds = (int) raw[7] & 0x3F;
    tc.frames = (int) raw[8] & 0x1F;
    tc.frameRate = frameRateFromMtcHourByte(hr);
    last = tc;
    hasLast = true;
    return tc;
  }

  if ((juce::uint8) raw[0] != 0xF1)
    return std::nullopt;

  const int data = (int) raw[1] & 0x7F;
  const int type = (data >> 4) & 0x7;
  const int nibble = data & 0x0F;
  nibbles[type] = nibble;
  if (! seen[type])
  {
    seen[type] = true;
    ++pieces;
  }

  for (int i = 0; i < 8; ++i)
    if (! seen[i])
      return std::nullopt;

  cuedeck::sync::TimecodeFrame tc;
  tc.frames = nibbles[0] | (nibbles[1] << 4);
  tc.seconds = nibbles[2] | (nibbles[3] << 4);
  tc.minutes = nibbles[4] | (nibbles[5] << 4);
  tc.hours = nibbles[6] | ((nibbles[7] & 0x1) << 4);
  const int rateCode = (nibbles[7] >> 1) & 0x3;
  switch (rateCode)
  {
    case 0: tc.frameRate = 24; break;
    case 1: tc.frameRate = 25; break;
    case 2: tc.frameRate = 30; break; // 29.97 drop — tratado como 30 no fixture
    case 3: tc.frameRate = 30; break;
    default: tc.frameRate = 25; break;
  }

  tc.frames &= 0x1F;
  tc.seconds &= 0x3F;
  tc.minutes &= 0x3F;
  tc.hours &= 0x1F;

  last = tc;
  hasLast = true;
  // Mantém a janela a deslizar: novo ciclo começa no type 0.
  if (type == 7)
  {
    for (int i = 0; i < 8; ++i)
      seen[i] = false;
    pieces = 0;
  }
  return tc;
}

juce::String MtcQuarterFrameDecoder::statusText() const
{
  if (! hasLast)
    return cuedeck::u8s(u8"MTC: à espera de quarter-frames (sintético; não é hardware).");

  char buf[48];
  std::snprintf(buf, sizeof(buf), "%02d:%02d:%02d:%02d @ %d fps",
                last.hours, last.minutes, last.seconds, last.frames, last.frameRate);
  return cuedeck::u8s(u8"MTC: ") + juce::String(buf) + cuedeck::u8s(u8" (IN sintético)");
}
}

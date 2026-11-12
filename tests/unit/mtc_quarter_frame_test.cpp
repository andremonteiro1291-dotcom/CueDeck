#include "control/MtcQuarterFrameDecoder.h"

#include <cstdlib>
#include <iostream>

static juce::MidiMessage qf(int type, int nibble)
{
  const juce::uint8 bytes[2] = { 0xF1, (juce::uint8) (((type & 7) << 4) | (nibble & 0x0F)) };
  return juce::MidiMessage(bytes, 2);
}

int main()
{
  cuedeck::control::MtcQuarterFrameDecoder dec;

  // 01:02:03:04 @ 25 fps
  // frames 4 → low 4 high 0
  // seconds 3 → 3 / 0
  // minutes 2 → 2 / 0
  // hours 1 → 1 / rate 25 => rateCode 1 => nibble7 = (1<<1)|0 = 2, hours high bit 0
  const int seq[][2] = {
    { 0, 4 }, { 1, 0 }, { 2, 3 }, { 3, 0 },
    { 4, 2 }, { 5, 0 }, { 6, 1 }, { 7, 2 }
  };

  std::optional<cuedeck::sync::TimecodeFrame> got;
  for (const auto& s : seq)
  {
    got = dec.handleMessage(qf(s[0], s[1]));
  }

  if (! got.has_value())
  {
    std::cerr << "Frame MTC incompleto\n";
    return EXIT_FAILURE;
  }
  if (got->hours != 1 || got->minutes != 2 || got->seconds != 3 || got->frames != 4
      || got->frameRate != 25)
  {
    std::cerr << "Frame MTC divergente\n";
    return EXIT_FAILURE;
  }

  if (dec.handleMessage(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100)).has_value())
  {
    std::cerr << "Note On não é MTC\n";
    return EXIT_FAILURE;
  }

  // Full Frame SysEx: 10:11:12:13 @ 25 fps (rate code 1 << 5)
  const juce::uint8 full[] = {
    0xF0, 0x7F, 0x7F, 0x01, 0x01,
    (juce::uint8) (0x20 | 10), 11, 12, 13,
    0xF7
  };
  const auto fullFrame = dec.handleMessage(juce::MidiMessage(full, (int) sizeof(full)));
  if (! fullFrame.has_value()
      || fullFrame->hours != 10 || fullFrame->minutes != 11
      || fullFrame->seconds != 12 || fullFrame->frames != 13
      || fullFrame->frameRate != 25)
  {
    std::cerr << "Full Frame SysEx falhou\n";
    return EXIT_FAILURE;
  }

  std::cout << "mtc_quarter_frame_ok\n";
  return EXIT_SUCCESS;
}

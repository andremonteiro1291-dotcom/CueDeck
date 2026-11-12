#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <cstdint>

namespace cuedeck::control
{
/** Evita loops IN→OUT→IN: mensagens que acabámos de enviar não disparam comandos. */
class MidiLoopGuard
{
public:
  void rememberOutbound(const juce::MidiMessage& message, double hostTimeSec) noexcept;
  bool isLikelyEcho(const juce::MidiMessage& message, double hostTimeSec) const noexcept;

  static constexpr double kWindowSec = 0.08;

private:
  struct Entry
  {
    int type = 0; // 1 note, 2 cc
    int number = -1;
    int channel = 0;
    double timeSec = -1.0;
  };

  std::array<Entry, 16> recent {};
  int write = 0;
};
}

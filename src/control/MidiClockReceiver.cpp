#include "control/MidiClockReceiver.h"
#include "app/Utf8.h"

namespace cuedeck::control
{
void MidiClockReceiver::reset() noexcept
{
  running = false;
  ticks = 0;
  lastClockHostSec = -1.0;
  bpm = 0.0;
  songPosSixteenths = -1;
}

bool MidiClockReceiver::handleMessage(const juce::MidiMessage& message, double hostTimeSec) noexcept
{
  const auto* raw = message.getRawData();
  const int size = message.getRawDataSize();
  if (raw == nullptr || size < 1)
    return false;

  const auto status = (juce::uint8) raw[0];

  // Song Position Pointer: F2 lsb msb — posição em 16ª notas.
  if (status == 0xF2 && size >= 3)
  {
    songPosSixteenths = (int) (raw[1] | (raw[2] << 7));
    return true;
  }

  if (status == 0xFA) // Start
  {
    running = true;
    ticks = 0;
    lastClockHostSec = -1.0;
    return true;
  }
  if (status == 0xFB) // Continue
  {
    running = true;
    lastClockHostSec = -1.0;
    return true;
  }
  if (status == 0xFC) // Stop
  {
    running = false;
    lastClockHostSec = -1.0;
    return true;
  }
  if (status == 0xF8) // Timing Clock
  {
    ++ticks;
    if (lastClockHostSec >= 0.0 && hostTimeSec > lastClockHostSec)
    {
      const double dt = hostTimeSec - lastClockHostSec;
      if (dt > 1.0e-4 && dt < 0.5)
      {
        // 24 ticks por semínima → BPM = 60 / (dt * 24)
        const double instant = 60.0 / (dt * 24.0);
        bpm = bpm > 1.0 ? (bpm * 0.85 + instant * 0.15) : instant;
      }
    }
    lastClockHostSec = hostTimeSec;
    return true;
  }

  return false;
}

juce::String MidiClockReceiver::statusText() const
{
  juce::String s = cuedeck::u8s(u8"MIDI Clock: ");
  s += running ? cuedeck::u8s(u8"a correr") : cuedeck::u8s(u8"parado");
  s += cuedeck::u8s(u8" · ticks=") + juce::String((juce::int64) ticks);
  if (bpm > 1.0)
    s += cuedeck::u8s(u8" · ~") + juce::String(bpm, 1) + " BPM";
  if (songPosSixteenths >= 0)
    s += cuedeck::u8s(u8" · SPP=") + juce::String(songPosSixteenths);
  s += cuedeck::u8s(u8" (não comanda o áudio)");
  return s;
}
}

#include "control/MidiClockReceiver.h"

#include <cstdlib>
#include <iostream>

int main()
{
  cuedeck::control::MidiClockReceiver clock;

  const juce::uint8 start[] = { 0xFA };
  if (! clock.handleMessage(juce::MidiMessage(start, 1), 0.0) || ! clock.isRunning())
  {
    std::cerr << "Start falhou\n";
    return EXIT_FAILURE;
  }

  double t = 0.0;
  const juce::uint8 tick[] = { 0xF8 };
  // 120 BPM → semínima = 0.5 s → tick = 0.5/24
  const double dt = 0.5 / 24.0;
  for (int i = 0; i < 48; ++i)
  {
    t += dt;
    if (! clock.handleMessage(juce::MidiMessage(tick, 1), t))
    {
      std::cerr << "Clock tick falhou\n";
      return EXIT_FAILURE;
    }
  }

  if (clock.clockTicks() != 48)
  {
    std::cerr << "ticks=" << clock.clockTicks() << "\n";
    return EXIT_FAILURE;
  }
  if (clock.estimatedBpm() < 110.0 || clock.estimatedBpm() > 130.0)
  {
    std::cerr << "BPM fora de faixa: " << clock.estimatedBpm() << "\n";
    return EXIT_FAILURE;
  }

  const juce::uint8 spp[] = { 0xF2, 0x10, 0x00 }; // 16
  if (! clock.handleMessage(juce::MidiMessage(spp, 3), t) || clock.songPositionSixteenths() != 16)
  {
    std::cerr << "SPP falhou\n";
    return EXIT_FAILURE;
  }

  const juce::uint8 stop[] = { 0xFC };
  if (! clock.handleMessage(juce::MidiMessage(stop, 1), t + 0.1) || clock.isRunning())
  {
    std::cerr << "Stop falhou\n";
    return EXIT_FAILURE;
  }

  // Note On não é clock
  if (clock.handleMessage(juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), t + 0.2))
  {
    std::cerr << "Note On não deve ser clock\n";
    return EXIT_FAILURE;
  }

  std::cout << "midi_clock_ok bpm=" << clock.estimatedBpm() << "\n";
  return EXIT_SUCCESS;
}

#include "control/MidiLoopGuard.h"

#include <cstdlib>
#include <iostream>

int main()
{
  cuedeck::control::MidiLoopGuard guard;
  const auto note = juce::MidiMessage::noteOn(1, 36, (juce::uint8) 100);

  if (guard.isLikelyEcho(note, 1.0))
  {
    std::cerr << "Não deveria haver eco antes de enviar\n";
    return EXIT_FAILURE;
  }

  guard.rememberOutbound(note, 1.0);
  if (! guard.isLikelyEcho(note, 1.02))
  {
    std::cerr << "Eco imediato não detectado\n";
    return EXIT_FAILURE;
  }

  if (guard.isLikelyEcho(note, 1.0 + cuedeck::control::MidiLoopGuard::kWindowSec + 0.05))
  {
    std::cerr << "Eco fora da janela\n";
    return EXIT_FAILURE;
  }

  if (guard.isLikelyEcho(juce::MidiMessage::noteOn(1, 37, (juce::uint8) 100), 1.02))
  {
    std::cerr << "Nota diferente não é eco\n";
    return EXIT_FAILURE;
  }

  std::cout << "midi_loop_guard_ok\n";
  return EXIT_SUCCESS;
}

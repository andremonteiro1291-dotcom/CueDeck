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

  // CC: mesma lógica de eco; SysEx/outros tipos não entram no anel.
  const auto cc = juce::MidiMessage::controllerEvent(1, 7, 64);
  if (guard.isLikelyEcho(cc, 2.0))
  {
    std::cerr << "CC sem outbound não é eco\n";
    return EXIT_FAILURE;
  }
  guard.rememberOutbound(cc, 2.0);
  if (! guard.isLikelyEcho(cc, 2.01))
  {
    std::cerr << "Eco CC imediato não detectado\n";
    return EXIT_FAILURE;
  }
  if (guard.isLikelyEcho(juce::MidiMessage::controllerEvent(1, 8, 64), 2.01))
  {
    std::cerr << "CC diferente não é eco\n";
    return EXIT_FAILURE;
  }
  const auto prog = juce::MidiMessage::programChange(1, 10);
  guard.rememberOutbound(prog, 3.0);
  if (guard.isLikelyEcho(prog, 3.01))
  {
    std::cerr << "ProgramChange não deve ser tratado como eco\n";
    return EXIT_FAILURE;
  }

  std::cout << "midi_loop_guard_ok\n";
  return EXIT_SUCCESS;
}

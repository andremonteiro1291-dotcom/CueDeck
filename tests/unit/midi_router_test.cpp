#include "control/MidiCommandRouter.h"

#include <cstdlib>
#include <iostream>

static bool expectCommand(const cuedeck::control::MidiCommandRouter& router,
                          const juce::MidiMessage& msg,
                          cuedeck::control::Command expected,
                          const char* label)
{
  const auto cmd = router.processIncomingMessage(msg);
  if (! cmd.has_value() || *cmd != expected)
  {
    std::cerr << "Falha MIDI: " << label << "\n";
    return false;
  }
  return true;
}

static bool expectNone(const cuedeck::control::MidiCommandRouter& router,
                       const juce::MidiMessage& msg,
                       const char* label)
{
  if (router.processIncomingMessage(msg).has_value())
  {
    std::cerr << "Não esperava comando: " << label << "\n";
    return false;
  }
  return true;
}

int main()
{
  cuedeck::control::MidiCommandRouter router;

  using cuedeck::control::Command;

  if (! expectCommand(router, juce::MidiMessage::noteOn(1, 36, (juce::uint8) 100), Command::Go, "NoteOn Go"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::noteOn(1, 37, (juce::uint8) 100), Command::StopAll, "NoteOn Stop"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::noteOn(1, 38, (juce::uint8) 100), Command::Panic, "NoteOn Panic"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::noteOn(1, 39, (juce::uint8) 100), Command::PauseAll, "NoteOn Pause"))
    return EXIT_FAILURE;

  if (! expectCommand(router, juce::MidiMessage::controllerEvent(1, 16, 127), Command::Go, "CC Go"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::controllerEvent(1, 17, 64), Command::StopAll, "CC Stop"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::controllerEvent(1, 18, 1), Command::Panic, "CC Panic"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::controllerEvent(1, 19, 90), Command::PauseAll, "CC Pause"))
    return EXIT_FAILURE;

  if (! expectNone(router, juce::MidiMessage::noteOff(1, 36), "NoteOff"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOn(1, 36, (juce::uint8) 0), "NoteOn vel 0"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::controllerEvent(1, 16, 0), "CC valor 0"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), "Nota sem binding"))
    return EXIT_FAILURE;

  // Rebind customizado
  router.clearBindings();
  router.bindNoteOn(60, Command::Go, 2);
  if (! expectNone(router, juce::MidiMessage::noteOn(1, 60, (juce::uint8) 100), "Canal errado"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::noteOn(2, 60, (juce::uint8) 100), Command::Go, "Canal 2 Go"))
    return EXIT_FAILURE;

  std::cout << "midi_router_ok\n";
  return EXIT_SUCCESS;
}

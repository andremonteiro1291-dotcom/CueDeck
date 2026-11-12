#include "control/MidiCommandRouter.h"

#include <cstdlib>
#include <iostream>

static bool expectCommand(cuedeck::control::MidiCommandRouter& router,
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

static bool expectNone(cuedeck::control::MidiCommandRouter& router,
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

  if (! expectNone(router, juce::MidiMessage::noteOn(1, 36, (juce::uint8) 127), "NoteOn Go sem soltar"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOff(1, 36), "NoteOff"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOn(1, 36, (juce::uint8) 0), "NoteOn vel 0"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOn(1, 37, (juce::uint8) 0), "Stop vel 0"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOff(1, 37), "Stop NoteOff"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOn(1, 38, (juce::uint8) 0), "Panic vel 0"))
    return EXIT_FAILURE;
  if (! expectNone(router, juce::MidiMessage::noteOff(1, 38), "Panic NoteOff"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::noteOn(1, 36, (juce::uint8) 1), Command::Go, "NoteOn Go depois de soltar"))
    return EXIT_FAILURE;

  router.bindArmStandby(41);
  {
    const auto pressed = router.routeMessage(juce::MidiMessage::noteOn(1, 41, (juce::uint8) 100));
    if (pressed.command.has_value() || ! pressed.armStandby)
    {
      std::cerr << "Falha MIDI: NoteOn arma standby\n";
      return EXIT_FAILURE;
    }
    const auto again = router.routeMessage(juce::MidiMessage::noteOn(1, 41, (juce::uint8) 64));
    if (again.command.has_value() || again.armStandby)
    {
      std::cerr << "Falha MIDI: NoteOn standby sem soltar\n";
      return EXIT_FAILURE;
    }
    const auto zero = router.routeMessage(juce::MidiMessage::noteOn(1, 41, (juce::uint8) 0));
    if (zero.command.has_value() || zero.armStandby)
    {
      std::cerr << "Falha MIDI: standby vel 0\n";
      return EXIT_FAILURE;
    }
    const auto off = router.routeMessage(juce::MidiMessage::noteOff(1, 41));
    if (off.command.has_value() || off.armStandby)
    {
      std::cerr << "Falha MIDI: standby NoteOff\n";
      return EXIT_FAILURE;
    }
    const auto next = router.routeMessage(juce::MidiMessage::noteOn(1, 41, (juce::uint8) 20));
    if (next.command.has_value() || ! next.armStandby)
    {
      std::cerr << "Falha MIDI: NoteOn standby depois de soltar\n";
      return EXIT_FAILURE;
    }
  }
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

  // MIDI Learn: a pressão que ensina não dispara; a seguinte sim.
  router.clearBindings();
  router.beginLearn(Command::Panic);
  if (! router.isLearning())
  {
    std::cerr << "Learn deveria estar armado\n";
    return EXIT_FAILURE;
  }
  if (! expectNone(router, juce::MidiMessage::noteOn(1, 72, (juce::uint8) 100), "Learn não dispara"))
    return EXIT_FAILURE;
  if (router.isLearning())
  {
    std::cerr << "Learn deveria ter saído após a nota\n";
    return EXIT_FAILURE;
  }
  if (! expectNone(router, juce::MidiMessage::noteOff(1, 72), "Learn NoteOff"))
    return EXIT_FAILURE;
  if (! expectCommand(router, juce::MidiMessage::noteOn(1, 72, (juce::uint8) 90), Command::Panic, "Learn Panic"))
    return EXIT_FAILURE;

  {
    const auto exported = router.exportBindings();
    cuedeck::control::MidiCommandRouter restored;
    restored.applyBindings(exported);
    if (! expectNone(restored, juce::MidiMessage::noteOff(1, 72), "export NoteOff"))
      return EXIT_FAILURE;
    if (! expectCommand(restored, juce::MidiMessage::noteOn(1, 72, (juce::uint8) 80), Command::Panic, "export/import Panic"))
      return EXIT_FAILURE;
  }

  // Learn Arm Standby: a nota ensina sem tocar; a seguinte arma standby.
  {
    cuedeck::control::MidiCommandRouter armLearn;
    armLearn.clearBindings();
    armLearn.beginLearnArmStandby();
    if (! armLearn.isLearningArmStandby())
    {
      std::cerr << "Learn Arm Standby deveria estar armado\n";
      return EXIT_FAILURE;
    }
    const auto teach = armLearn.routeMessage(juce::MidiMessage::noteOn(1, 55, (juce::uint8) 100));
    if (teach.command.has_value() || teach.armStandby || armLearn.isLearning())
    {
      std::cerr << "Learn Arm Standby: a pressão que ensina não deve armar nem comandar\n";
      return EXIT_FAILURE;
    }
    armLearn.routeMessage(juce::MidiMessage::noteOff(1, 55));
    const auto armed = armLearn.routeMessage(juce::MidiMessage::noteOn(1, 55, (juce::uint8) 80));
    if (armed.command.has_value() || ! armed.armStandby)
    {
      std::cerr << "Learn Arm Standby: a nota seguinte deve armar standby\n";
      return EXIT_FAILURE;
    }
  }

  std::cout << "midi_router_ok\n";
  return EXIT_SUCCESS;
}

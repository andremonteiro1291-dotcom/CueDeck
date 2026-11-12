#include "control/MidiCommandRouter.h"

namespace cuedeck::control
{
MidiCommandRouter::MidiCommandRouter()
{
  applyDefaultBindings();
}

void MidiCommandRouter::clearBindings()
{
  bindings.clear();
}

void MidiCommandRouter::bindNoteOn(int noteNumber, Command command, int channel)
{
  bindings.insert_or_assign(Key { 1, noteNumber, channel }, command);
}

void MidiCommandRouter::bindControlChange(int controller, Command command, int channel)
{
  bindings.insert_or_assign(Key { 2, controller, channel }, command);
}

void MidiCommandRouter::applyDefaultBindings()
{
  clearBindings();
  // NoteOn (canal qualquer): C1–D#1 → Go / Stop / Panic / Pause
  bindNoteOn(36, Command::Go);
  bindNoteOn(37, Command::StopAll);
  bindNoteOn(38, Command::Panic);
  bindNoteOn(39, Command::PauseAll);
  // CC alternativos
  bindControlChange(16, Command::Go);
  bindControlChange(17, Command::StopAll);
  bindControlChange(18, Command::Panic);
  bindControlChange(19, Command::PauseAll);
}

std::optional<Command> MidiCommandRouter::lookup(int type, int number, int channel) const
{
  if (auto it = bindings.find(Key { type, number, channel }); it != bindings.end())
    return it->second;
  if (channel != 0)
  {
    if (auto it = bindings.find(Key { type, number, 0 }); it != bindings.end())
      return it->second;
  }
  return std::nullopt;
}

std::optional<Command> MidiCommandRouter::processIncomingMessage(const juce::MidiMessage& message) const
{
  if (message.isNoteOn() && message.getVelocity() > 0)
    return lookup(1, message.getNoteNumber(), message.getChannel());

  if (message.isController() && message.getControllerValue() > 0)
    return lookup(2, message.getControllerNumber(), message.getChannel());

  return std::nullopt;
}
}

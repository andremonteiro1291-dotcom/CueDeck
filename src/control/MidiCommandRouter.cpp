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
  armNotes.clear();
  heldNotes.clear();
}

void MidiCommandRouter::bindNoteOn(int noteNumber, Command command, int channel)
{
  armNotes.erase(Key { 1, noteNumber, channel });
  bindings.insert_or_assign(Key { 1, noteNumber, channel }, command);
}

void MidiCommandRouter::bindArmStandby(int noteNumber, int channel)
{
  bindings.erase(Key { 1, noteNumber, channel });
  armNotes.insert(Key { 1, noteNumber, channel });
}

void MidiCommandRouter::bindControlChange(int controller, Command command, int channel)
{
  bindings.insert_or_assign(Key { 2, controller, channel }, command);
}

void MidiCommandRouter::applyDefaultBindings()
{
  clearBindings();
  cancelLearn();
  // NoteOn (canal qualquer): C1–D#1 → Go / Stop / Panic / Pause.
  // A standby não tem nota de fábrica: liga-se com bindArmStandby.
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

void MidiCommandRouter::beginLearn(Command command)
{
  learnArmed = true;
  learnArmStandby = false;
  learnCommand = command;
}

void MidiCommandRouter::beginLearnArmStandby()
{
  learnArmed = true;
  learnArmStandby = true;
  learnCommand = Command::Go;
}

void MidiCommandRouter::cancelLearn() noexcept
{
  learnArmed = false;
  learnArmStandby = false;
}

std::optional<Command> MidiCommandRouter::learnTarget() const noexcept
{
  if (! learnArmed || learnArmStandby)
    return std::nullopt;
  return learnCommand;
}

namespace
{
juce::String commandToString(Command c)
{
  switch (c)
  {
    case Command::Go: return "Go";
    case Command::StopAll: return "StopAll";
    case Command::Panic: return "Panic";
    case Command::PauseAll: return "PauseAll";
    case Command::SelectCue: return "SelectCue";
  }
  return "Go";
}

std::optional<Command> commandFromString(const juce::String& s)
{
  if (s.equalsIgnoreCase("Go")) return Command::Go;
  if (s.equalsIgnoreCase("StopAll")) return Command::StopAll;
  if (s.equalsIgnoreCase("Panic")) return Command::Panic;
  if (s.equalsIgnoreCase("PauseAll")) return Command::PauseAll;
  return std::nullopt;
}
}

void MidiCommandRouter::applyBindings(const std::vector<cuedeck::persistence::MidiBinding>& nextBindings)
{
  if (nextBindings.empty())
  {
    applyDefaultBindings();
    return;
  }

  clearBindings();
  cancelLearn();
  for (const auto& b : nextBindings)
  {
    if (b.kind.equalsIgnoreCase("armStandby"))
    {
      bindArmStandby(b.number, b.channel);
      continue;
    }
    const auto cmd = commandFromString(b.command);
    if (! cmd.has_value())
      continue;
    if (b.kind.equalsIgnoreCase("cc"))
      bindControlChange(b.number, *cmd, b.channel);
    else
      bindNoteOn(b.number, *cmd, b.channel);
  }
}

std::vector<cuedeck::persistence::MidiBinding> MidiCommandRouter::exportBindings() const
{
  std::vector<cuedeck::persistence::MidiBinding> out;
  for (const auto& [key, cmd] : bindings)
  {
    cuedeck::persistence::MidiBinding b;
    b.kind = key.type == 2 ? "cc" : "note";
    b.number = key.number;
    b.channel = key.channel;
    b.command = commandToString(cmd);
    out.push_back(b);
  }
  for (const auto& key : armNotes)
  {
    cuedeck::persistence::MidiBinding b;
    b.kind = "armStandby";
    b.number = key.number;
    b.channel = key.channel;
    b.command = {};
    out.push_back(b);
  }
  return out;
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

int MidiCommandRouter::holdId(int channel, int noteNumber) noexcept
{
  return channel * 128 + noteNumber;
}

MidiRoute MidiCommandRouter::routeMessage(const juce::MidiMessage& message)
{
  MidiRoute result;

  // Note On com velocidade 0 é Note Off. O soltar não é comando.
  const bool zeroVelocity = message.isNoteOn(true) && message.getVelocity() <= 0;
  if (message.isNoteOff() || zeroVelocity)
  {
    heldNotes.erase(holdId(message.getChannel(), message.getNoteNumber()));
    return result;
  }

  if (learnArmed)
  {
    if (message.isNoteOn() && message.getVelocity() > 0)
    {
      if (learnArmStandby)
        bindArmStandby(message.getNoteNumber(), 0);
      else
        bindNoteOn(message.getNoteNumber(), learnCommand, 0);
      learnArmed = false;
      learnArmStandby = false;
      return result; // Learn não dispara o comando nesta pressão.
    }
    if (! learnArmStandby
        && message.isController() && message.getControllerValue() > 0)
    {
      bindControlChange(message.getControllerNumber(), learnCommand, 0);
      learnArmed = false;
      return result;
    }
  }

  if (message.isNoteOn() && message.getVelocity() > 0)
  {
    const int id = holdId(message.getChannel(), message.getNoteNumber());
    if (! heldNotes.insert(id).second)
      return result;

    const int note = message.getNoteNumber();
    const int channel = message.getChannel();
    const bool exactArm = armNotes.find(Key { 1, note, channel }) != armNotes.end();
    const bool wildcardArm = channel != 0 && armNotes.find(Key { 1, note, 0 }) != armNotes.end();
    const bool exactCommand = bindings.find(Key { 1, note, channel }) != bindings.end();
    if (exactArm || (wildcardArm && ! exactCommand))
    {
      result.armStandby = true;
      return result;
    }

    result.command = lookup(1, note, channel);
    if (! result.command.has_value())
      heldNotes.erase(id);
    return result;
  }

  if (message.isController() && message.getControllerValue() > 0)
    result.command = lookup(2, message.getControllerNumber(), message.getChannel());

  return result;
}

std::optional<Command> MidiCommandRouter::processIncomingMessage(const juce::MidiMessage& message)
{
  return routeMessage(message).command;
}
}

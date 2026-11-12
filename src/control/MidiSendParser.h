#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <optional>

namespace cuedeck::control
{
/** mediaPath MidiSend: note|noteoff|cc|pc|pb / … (canal 1–16). */
inline std::optional<juce::MidiMessage> parseMidiSendPath(const juce::String& path)
{
  auto parts = juce::StringArray::fromTokens(path, "/:", "");
  parts.removeEmptyStrings();
  if (parts.size() < 2)
    return std::nullopt;
  const auto kind = parts[0].trim().toLowerCase();
  const int number = parts[1].getIntValue();
  const int channel = parts.size() >= 3 ? juce::jlimit(1, 16, parts[2].getIntValue()) : 1;
  const int value = parts.size() >= 4 ? juce::jlimit(0, 127, parts[3].getIntValue()) : 100;
  if (kind == "note" || kind == "noteon")
  {
    if (number < 0 || number > 127)
      return std::nullopt;
    return juce::MidiMessage::noteOn(channel, number, (juce::uint8) value);
  }
  if (kind == "noteoff" || kind == "off")
  {
    if (number < 0 || number > 127)
      return std::nullopt;
    return juce::MidiMessage::noteOff(channel, number, (juce::uint8) value);
  }
  if (kind == "cc" || kind == "control")
  {
    if (number < 0 || number > 127)
      return std::nullopt;
    return juce::MidiMessage::controllerEvent(channel, number, value);
  }
  if (kind == "pc" || kind == "program")
  {
    if (number < 0 || number > 127)
      return std::nullopt;
    return juce::MidiMessage::programChange(channel, number);
  }
  if (kind == "pb" || kind == "pitch" || kind == "pitchbend")
  {
    // number = posição 0…16383 (8192 = centro). Canal em parts[2].
    if (number < 0 || number > 16383)
      return std::nullopt;
    return juce::MidiMessage::pitchWheel(channel, number);
  }
  if (kind == "cp" || kind == "channelpressure" || kind == "aftertouch")
  {
    // cp/pressure/ch — pressure em `number`.
    if (number < 0 || number > 127)
      return std::nullopt;
    return juce::MidiMessage::channelPressureChange(channel, number);
  }
  if (kind == "kp" || kind == "polypressure" || kind == "keypressure")
  {
    // kp/note/ch/pressure
    if (number < 0 || number > 127)
      return std::nullopt;
    return juce::MidiMessage::aftertouchChange(channel, number, value);
  }
  return std::nullopt;
}
}

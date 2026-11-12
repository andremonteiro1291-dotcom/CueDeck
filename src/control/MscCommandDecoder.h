#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <optional>

namespace cuedeck::control
{
/** Comandos MSC Sound (command format 0x10) reconhecidos. */
enum class MscCommand
{
  Go,
  Stop,
  Resume
};

/**
 * Decodifica MIDI Show Control mínimo (SysEx Universal Real-Time).
 * Formato: F0 7F <device> 02 10 <cmd> … F7
 * Device 0x7F = broadcast. Não inventa hardware; fixture sintético.
 */
class MscCommandDecoder
{
public:
  std::optional<MscCommand> handleMessage(const juce::MidiMessage& message) const noexcept;
  juce::String statusText() const;

private:
  mutable juce::String lastStatus { "MSC: à espera de SysEx Sound (sintético)." };
};
}

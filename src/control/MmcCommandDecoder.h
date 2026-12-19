#pragma once

#include "app/Utf8.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <optional>

namespace cuedeck::control
{
/** Comandos MMC mínimos reconhecidos (Universal Real-Time, sub-ID 06). */
enum class MmcCommand
{
  Stop,
  Play,
  Pause,
  /** LOCATE / shuttle / record / deferred — reconhecidos e recusados. */
  Refused
};

struct MmcDecoded
{
  MmcCommand command = MmcCommand::Stop;
};

/**
 * Decodifica MIDI Machine Control mínimo.
 * Formato (dados JUCE sem F0/F7): 7F <device> 06 <cmd>
 * Play → resumeAll (não é GO de cue). Fixture sintético; sem hardware.
 */
class MmcCommandDecoder
{
public:
  std::optional<MmcDecoded> handleMessage(const juce::MidiMessage& message) const noexcept;
  juce::String statusText() const;

private:
  mutable juce::String lastStatus { cuedeck::u8s(u8"MMC: à espera de SysEx (sintético).") };
};
}

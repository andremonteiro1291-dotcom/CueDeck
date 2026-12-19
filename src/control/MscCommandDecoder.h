#pragma once

#include "app/Utf8.h"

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

/** Resultado MSC: comando + Q_number/Q_list opcionais (ASCII até 0x00). */
struct MscDecoded
{
  MscCommand command = MscCommand::Go;
  /** Vazio = usar a standby actual. Ex.: "01", "1.5". */
  juce::String cueNumber;
  /** Q_list após o 00. Vazio ou "1" = lista única do projecto. */
  juce::String cueList;
  /** true se Q_list veio preenchido com valor ≠ "1" (CueDeck só tem uma lista). */
  bool unsupportedCueList = false;
  /** true se veio Q_path (terceiro campo) — não suportado neste marco. */
  bool unsupportedCuePath = false;
  juce::String cuePath;
};

/**
 * Decodifica MIDI Show Control mínimo (SysEx Universal Real-Time).
 * Formato: F0 7F <device> 02 10 <cmd> [Q_number…] [00 Q_list…] F7
 * Device 0x7F = broadcast. Não inventa hardware; fixture sintético.
 */
class MscCommandDecoder
{
public:
  std::optional<MscDecoded> handleMessage(const juce::MidiMessage& message) const noexcept;
  juce::String statusText() const;

private:
  mutable juce::String lastStatus { cuedeck::u8s(u8"MSC: à espera de SysEx Sound (sintético).") };
};
}

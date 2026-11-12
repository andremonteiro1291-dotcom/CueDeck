#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>

namespace cuedeck::control
{
/**
 * Receptor MIDI Clock IN (24 PPQN). Não comanda o transporte de áudio.
 * Tempo musical ≠ timecode. Song Position em 16ª notas MIDI.
 */
class MidiClockReceiver
{
public:
  void reset() noexcept;

  /** Processa uma mensagem. Devolve true se era mensagem de clock/transporte MIDI. */
  bool handleMessage(const juce::MidiMessage& message, double hostTimeSec) noexcept;

  bool isRunning() const noexcept { return running; }
  std::uint64_t clockTicks() const noexcept { return ticks; }
  /** BPM estimado a partir dos últimos intervalos F8. 0 se insuficiente. */
  double estimatedBpm() const noexcept { return bpm; }
  /** Posição em 16ª notas (SPP), ou -1 se desconhecida. */
  int songPositionSixteenths() const noexcept { return songPosSixteenths; }
  juce::String statusText() const;

private:
  bool running = false;
  std::uint64_t ticks = 0;
  double lastClockHostSec = -1.0;
  double bpm = 0.0;
  int songPosSixteenths = -1;
};
}

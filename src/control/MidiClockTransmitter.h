#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>
#include <functional>
#include <vector>

namespace cuedeck::control
{
/**
 * Emite MIDI Clock OUT (24 PPQN). Desligado por omissão.
 * Não sincroniza o PA — só gera mensagens F8/FA/FC no ritmo pedido.
 */
class MidiClockTransmitter
{
public:
  using SendFn = std::function<void(const juce::MidiMessage&)>;

  void setEnabled(bool shouldEnable) noexcept;
  bool isEnabled() const noexcept { return enabled; }

  void setBpm(double nextBpm) noexcept;
  double bpm() const noexcept { return bpmValue; }

  void setSendCallback(SendFn callback);

  /** Liga o gerador e devolve Start (0xFA) se habilitado. */
  std::vector<juce::MidiMessage> start();
  /** Retoma sem zerar ticks; devolve Continue (0xFB). */
  std::vector<juce::MidiMessage> continuePlayback();
  /** Para e devolve Stop (0xFC) se estava a correr. */
  std::vector<juce::MidiMessage> stop();
  bool isRunning() const noexcept { return running; }

  /** Avança o gerador. Devolve as mensagens a enviar neste intervalo. */
  std::vector<juce::MidiMessage> advance(double deltaSec);

  std::uint64_t ticksSent() const noexcept { return ticks; }

private:
  bool enabled = false;
  bool running = false;
  double bpmValue = 120.0;
  double phaseSec = 0.0;
  std::uint64_t ticks = 0;
  SendFn send;
};
}

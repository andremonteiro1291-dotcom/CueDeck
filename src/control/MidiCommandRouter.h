#pragma once

#include "control/CommandDispatcher.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <optional>
#include <unordered_map>

namespace cuedeck::control
{
/**
 * Mapeia NoteOn / Control Change para comandos lógicos (sem hardware).
 * Pause → PauseAll, Stop → StopAll.
 */
class MidiCommandRouter
{
public:
  MidiCommandRouter();

  void clearBindings();

  /** NoteOn (velocity > 0). channel 1–16, ou 0 = qualquer canal. */
  void bindNoteOn(int noteNumber, Command command, int channel = 0);

  /** CC com valor > 0 dispara o comando. channel 0 = qualquer. */
  void bindControlChange(int controller, Command command, int channel = 0);

  /** Ligações por defeito CueDeck (testáveis sem device). */
  void applyDefaultBindings();

  std::optional<Command> processIncomingMessage(const juce::MidiMessage& message) const;

private:
  struct Key
  {
    int type = 0; // 1 = note, 2 = cc
    int number = 0;
    int channel = 0; // 0 = wildcard

    bool operator==(const Key& other) const noexcept
    {
      return type == other.type && number == other.number && channel == other.channel;
    }
  };

  struct KeyHash
  {
    std::size_t operator()(const Key& k) const noexcept
    {
      return (std::size_t) (k.type * 100000 + k.number * 100 + k.channel);
    }
  };

  std::optional<Command> lookup(int type, int number, int channel) const;

  std::unordered_map<Key, Command, KeyHash> bindings;
};
}

#pragma once

#include "control/CommandDispatcher.h"
#include "persistence/ProjectStore.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace cuedeck::control
{
/**
 * Mapeia NoteOn / Control Change para comandos lógicos (sem hardware).
 * Note On com velocidade 1–127 é a pressão. Note On com velocidade 0 e Note Off
 * são o soltar e não disparam. Outra pressão da mesma nota, antes de soltar, também não.
 * Pause → PauseAll, Stop → StopAll. Armar a standby não toca.
 */
struct MidiRoute
{
  std::optional<Command> command;
  bool armStandby = false;
};

class MidiCommandRouter
{
public:
  MidiCommandRouter();

  void clearBindings();

  /** NoteOn (velocity > 0). channel 1–16, ou 0 = qualquer canal. */
  void bindNoteOn(int noteNumber, Command command, int channel = 0);

  /** A nota avança a standby uma cue e não toca. channel 0 = qualquer canal. */
  void bindArmStandby(int noteNumber, int channel = 0);

  /** CC com valor > 0 dispara o comando. channel 0 = qualquer. */
  void bindControlChange(int controller, Command command, int channel = 0);

  /** Ligações por defeito CueDeck (testáveis sem device). Sem nota de fábrica para a standby. */
  void applyDefaultBindings();

  /** Próxima Note On / CC com valor > 0 liga-se a este comando e sai do Learn. */
  void beginLearn(Command command);
  /** Próxima Note On liga-se a armStandby (avança standby sem tocar). */
  void beginLearnArmStandby();
  void cancelLearn() noexcept;
  bool isLearning() const noexcept { return learnArmed; }
  bool isLearningArmStandby() const noexcept { return learnArmed && learnArmStandby; }
  std::optional<Command> learnTarget() const noexcept;

  /** Substitui as ligações por uma lista persistida. Lista vazia → defaults. */
  void applyBindings(const std::vector<cuedeck::persistence::MidiBinding>& bindings);
  std::vector<cuedeck::persistence::MidiBinding> exportBindings() const;

  /** Comando da pressão. Soltar e velocidade 0 devolvem vazio. */
  std::optional<Command> processIncomingMessage(const juce::MidiMessage& message);

  /** Igual a processIncomingMessage, e indica se a pressão arma a standby. */
  MidiRoute routeMessage(const juce::MidiMessage& message);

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
  static int holdId(int channel, int noteNumber) noexcept;

  std::unordered_map<Key, Command, KeyHash> bindings;
  std::unordered_set<Key, KeyHash> armNotes;
  std::unordered_set<int> heldNotes;
  bool learnArmed = false;
  bool learnArmStandby = false;
  Command learnCommand = Command::Go;
};
}

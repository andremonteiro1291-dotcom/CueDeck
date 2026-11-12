#pragma once

#include "audio/AudioEngine.h"
#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"
#include "sync/LtcRoundTrip.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <functional>
#include <optional>
#include <vector>

namespace cuedeck::control
{
enum class Command
{
  Go,
  PauseAll,
  StopAll,
  Panic,
  SelectCue
};

class CommandDispatcher
{
public:
  ~CommandDispatcher();

  void bind(cuedeck::cues::CueScheduler& scheduler,
            cuedeck::audio::AudioEngine& engine,
            cuedeck::persistence::ProjectStore& store);

  /** Emite MIDI Send de cue (Note/CC). Opcional. */
  std::function<void(const juce::MidiMessage&)> onMidiSendMessage;
  /** Cue Timecode: posiciona o TC interno (mediaPath HH:MM:SS:FF). */
  std::function<void(const cuedeck::sync::TimecodeFrame&)> onTimecodeCue;
  /** Cue Snapshot: aplica gains de bus (mediaPath = id ou nome do snapshot). */
  std::function<bool(const juce::String& snapshotIdOrName, juce::String& error)> onSnapshotRecall;

  void dispatch(Command command);
  void stopCue(const juce::String& cueId);
  void setTimecodeEnabled(bool enabled) noexcept { timecodeEnabled = enabled; }
  void selectCue(const juce::String& cueId);

  std::uint64_t lastPlayGeneration() const noexcept { return lastGeneration; }
  juce::String getLastError() const { return lastError; }

private:
  bool playAudio(const juce::File& file, const juce::String& busId,
                 const juce::String& label, double gainDb, const juce::String& cueId,
                 const cuedeck::audio::PlayRegion& region, juce::String& error);
  bool timecodeEnabled = true;
  /** Dispara a cue em standby uma vez. Sem ficheiro, ou com ficheiro em falta, não arma nem avança.
      Áudio AutoContinue, depois de tocar, dispara a standby seguinte no mesmo GO.
      autoContinueDepth limita esse salto a um: a cue seguinte não puxa outra por AutoContinue de áudio. */
  void fireStandbyCue(int autoContinueDepth = 0);
  /** Grupo paralelo. Devolve true se o tipo era Group e o GO ficou tratado.
      AutoFollow não avança já: cada filho fica armado e a seguinte só parte
      quando o último desses filhos acaba sozinho. */
  bool fireParallelGroup(const std::vector<juce::String>& childCueIds,
                         int indexBefore,
                         const juce::String& groupId,
                         const juce::String& groupTransition);
  /** Último filho armado do grupo: avança a standby e dispara a cue seguinte. */
  void fireGroupFollowIfLast(const juce::String& groupId, std::uint64_t generation);
  /** Playlist: primeiro filho agora; os seguintes quando o anterior acaba sozinho. */
  bool firePlaylist(const std::vector<juce::String>& childCueIds, int indexBefore);
  bool continuePlaylist(const juce::String& endedCueId);
  /** Grupo Sequential: só o primeiro filho de áudio no GO; os seguintes quando o anterior acaba. */
  bool fireSequentialGroup(const std::vector<juce::String>& childCueIds, int indexBefore);
  bool continueSequentialGroup(const juce::String& endedCueId);
  void onVoiceEndedNaturally(const juce::String& cueId);
  void rememberFollow(const juce::String& cueId, const juce::String& transition, bool loop, std::uint64_t generation);

  struct FollowArm
  {
    juce::String cueId;
    std::uint64_t generation = 0;
    /** Grupo paralelo em AutoFollow. Vazio = seguimento da própria cue. */
    juce::String groupId;
  };

  struct PlaylistChain
  {
    juce::String currentChildId;
    std::vector<juce::String> pendingChildIds;
    std::uint64_t generation = 0;
  };

  struct GroupSequentialChain
  {
    juce::String currentChildId;
    std::vector<juce::String> pendingChildIds;
    std::uint64_t generation = 0;
  };

  cuedeck::cues::CueScheduler* scheduler = nullptr;
  cuedeck::audio::AudioEngine* engine = nullptr;
  cuedeck::persistence::ProjectStore* store = nullptr;
  std::uint64_t lastGeneration = 0;
  double lastStopFadeSec = 0.0;
  juce::String lastError;
  std::vector<FollowArm> followArms;
  std::optional<PlaylistChain> playlistChain;
  std::optional<GroupSequentialChain> groupSequentialChain;
};
}

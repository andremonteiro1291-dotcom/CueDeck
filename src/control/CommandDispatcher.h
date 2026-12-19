#pragma once

#include "audio/AudioEngine.h"
#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"
#include "sync/LtcRoundTrip.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <cstdint>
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
  SelectCue,
  CorrectLastGo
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
  /**
   * Play independente: toca/retoma a cue de áudio indicada sem alterar standby,
   * sem AutoFollow lateral e sem a caixa exclusiva de GO.
   */
  bool playCueIndependent(const juce::String& cueId, juce::String& error);
  void setTimecodeEnabled(bool enabled) noexcept { timecodeEnabled = enabled; }
  /** Debounce do GO em ms (0 = desligado). Omissão 250. */
  void setGoDebounceMs(int ms) noexcept { goDebounceMs = juce::jmax(0, ms); }
  int getGoDebounceMs() const noexcept { return goDebounceMs; }
  void selectCue(const juce::String& cueId);

  std::uint64_t lastPlayGeneration() const noexcept { return lastGeneration; }
  juce::String getLastError() const { return lastError; }

  /**
   * Override temporário de início (ensaiar a partir de marca).
   * Consome-se no próximo play da cue indicada.
   */
  void setRehearsalStartOverride(const juce::String& cueId, double timeSec);
  void clearRehearsalStartOverride() noexcept;

  /** Para vozes do último GO manual e re-arma a standby sem disparar. */
  bool correctLastGo(juce::String& error);

private:
  bool playAudio(const juce::File& file, const juce::String& busId,
                 const juce::String& label, double gainDb, const juce::String& cueId,
                 const cuedeck::audio::PlayRegion& region, juce::String& error);
  bool timecodeEnabled = true;
  /** Dispara a cue em standby. Continue/Follow referem-se à ENTRADA da cue
      seguinte (não à saída desta). autoContinueDepth limita Continue em cadeia. */
  void fireStandbyCue(int autoContinueDepth = 0);
  /** Grupo paralelo. Devolve true se o tipo era Group e o GO ficou tratado.
      Se a cue a seguir ao grupo tiver entrada Follow, os filhos ficam armados
      e essa cue só parte quando o último filho acaba sozinho. */
  bool fireParallelGroup(const std::vector<juce::String>& childCueIds,
                         int indexBefore,
                         const juce::String& groupId,
                         const juce::String& groupTransition);
  /** Último filho armado do grupo: dispara a cue em standby (entrada Follow). */
  void fireGroupFollowIfLast(const juce::String& groupId, std::uint64_t generation);
  /** Após disparar `firedCueId`: lê a entrada da standby (próxima) e aplica
      Continue/TIME 0 (mesmo GO), TIME>0 (armWait), ou Follow (fim natural).
      Instantâneas: Follow≈Continue. */
  void armNextEntryAfterFire(const juce::String& firedCueId,
                             bool firedLoop,
                             std::uint64_t generation,
                             int autoContinueDepth,
                             bool firedAlreadyEnded = false);
  /** Playlist: primeiro filho agora; os seguintes quando o anterior acaba sozinho. */
  bool firePlaylist(const std::vector<juce::String>& childCueIds, int indexBefore);
  bool continuePlaylist(const juce::String& endedCueId);
  /** Grupo Sequential: só o primeiro filho de áudio no GO; os seguintes quando o anterior acaba. */
  bool fireSequentialGroup(const std::vector<juce::String>& childCueIds, int indexBefore);
  bool continueSequentialGroup(const juce::String& endedCueId);
  void onVoiceEndedNaturally(const juce::String& cueId);
  void rememberFollow(const juce::String& cueId, const juce::String& transition, bool loop, std::uint64_t generation);
  void rememberEntryDelay(const juce::String& cueId, std::uint64_t generation);
  void clearEntryDelayArm(const juce::String& cueId);
  juce::String entryModeForCueId(const juce::String& cueId) const;
  bool acceptGoDebounce();
  void applyStopPreviousOnGo(const juce::String& newCueId, double newFadeInSec,
                             double& effectiveFadeInSec);

  struct FollowArm
  {
    juce::String cueId;
    std::uint64_t generation = 0;
    /** Grupo paralelo em AutoFollow. Vazio = seguimento da própria cue. */
    juce::String groupId;
  };

  /** Atraso TIME: wait no motor com o id da cue em standby; ao fim dispara se ainda for a standby. */
  struct EntryDelayArm
  {
    juce::String cueId;
    std::uint64_t generation = 0;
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

  void rememberManualGoLaunch(const std::vector<juce::String>& cueIds,
                              const juce::String& standbyRestoreId = {});

  cuedeck::cues::CueScheduler* scheduler = nullptr;
  cuedeck::audio::AudioEngine* engine = nullptr;
  cuedeck::persistence::ProjectStore* store = nullptr;
  std::uint64_t lastGeneration = 0;
  double lastStopFadeSec = 0.0;
  juce::String lastError;
  int goDebounceMs = 250;
  std::int64_t lastGoAcceptedMs = 0;
  std::vector<FollowArm> followArms;
  std::vector<EntryDelayArm> entryDelayArms;
  std::optional<PlaylistChain> playlistChain;
  std::optional<GroupSequentialChain> groupSequentialChain;

  struct LastManualGo
  {
    std::uint64_t generation = 0;
    std::vector<juce::String> cueIds;
    juce::String standbyRestoreId;
  };
  std::optional<LastManualGo> lastManualGo;

  juce::String rehearsalOverrideCueId;
  double rehearsalOverrideSec = 0.0;
  bool hasRehearsalOverride = false;
};
}

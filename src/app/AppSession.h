#pragma once

#include "app/AppView.h"
#include "app/PreflightService.h"
#include "app/SessionLock.h"
#include "audio/AudioEngine.h"
#include "control/CommandDispatcher.h"
#include "control/MidiClockReceiver.h"
#include "control/MidiClockTransmitter.h"
#include "control/MidiCommandRouter.h"
#include "control/MidiLoopGuard.h"
#include "control/MmcCommandDecoder.h"
#include "control/MscCommandDecoder.h"
#include "control/MtcQuarterFrameDecoder.h"
#include "control/TimecodeClock.h"
#include "cues/CueScheduler.h"
#include "cues/PadBank.h"
#include "media/MediaImporter.h"
#include "media/MediaLibrary.h"
#include "diagnostics/DiagnosticExport.h"
#include "persistence/AppPreferences.h"
#include "persistence/ProjectPackage.h"
#include "persistence/ProjectStore.h"
#include "persistence/ProjectVersionHistory.h"
#include "persistence/RecentProjectsStore.h"
#include "platform/WindowsSleepGuard.h"
#include "plugins/PluginHostController.h"
#include "remote/QrCode.h"
#include "remote/RemoteControlApi.h"
#include "remote/RemoteHttpServer.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_graphics/juce_graphics.h>

#include <atomic>
#include <memory>
#include <vector>

namespace cuedeck::app
{
/** Modos exclusivos. Ensaio (omissão) = editar/ensaiar; Espetáculo = estrutura bloqueada. */
enum class SessionMode
{
  Ensaio,
  Espetaculo
};

/** Estado partilhado da aplicação — UI só observa e despacha comandos. */
class AppSession final : private juce::MidiInputCallback
{
public:
  AppSession();
  ~AppSession() override;

  void initialise();
  void shutdown();

  cuedeck::persistence::ProjectStore& store() noexcept { return projectStore; }
  const cuedeck::persistence::ProjectStore& store() const noexcept { return projectStore; }
  cuedeck::audio::AudioEngine& engine() noexcept { return audioEngine; }
  cuedeck::cues::CueScheduler& cues() noexcept { return scheduler; }
  cuedeck::cues::PadBank& pads() noexcept { return padBank; }
  cuedeck::control::CommandDispatcher& dispatcher() noexcept { return commands; }
  cuedeck::plugins::PluginHostController& plugins() noexcept { return pluginHost; }
  cuedeck::media::MediaLibrary& library() noexcept { return mediaLibrary; }
  cuedeck::control::TimecodeClock& timecode() noexcept { return tcClock; }
  cuedeck::control::MidiCommandRouter& midi() noexcept { return midiRouter; }
  cuedeck::control::MidiClockReceiver& midiClock() noexcept { return midiClockIn; }
  juce::String midiClockStatus() const;
  cuedeck::control::MidiClockTransmitter& midiClockOut() noexcept { return midiClockTx; }
  juce::String mtcStatus() const { return juce::String("LTC / MTC desativados"); }
  juce::String mscStatus() const { return mscDecoder.statusText(); }
  juce::String mmcStatus() const { return mmcDecoder.statusText(); }
  juce::String midiOutputFeedbackStatus() const { return midiOutputStatus; }

  AppView currentView() const noexcept { return view; }
  void setView(AppView v) noexcept { view = v; }

  SessionMode mode() const noexcept { return sessionMode; }
  void setMode(SessionMode next) noexcept;

  juce::File demoWavPath() const { return demoWav; }
  juce::File demoProjectPath() const { return demoProject; }
  juce::String lastStatus() const { return statusMessage; }
  /**
   * Cronómetro de show (Ensaio e Espetáculo): arranca no 1.º GO aceite
   * (UI, MIDI ou remoto). Sincroniza texto para API remota/produção.
   */
  void syncShowStopwatch();
  bool isShowStopwatchStarted() const noexcept { return showStopwatchStarted; }
  juce::String showStopwatchText() const { return remoteShowStopwatch; }
  void toggleShowStopwatchPause();
  void resetShowStopwatch();
  bool previousSessionCrashed() const noexcept
  {
    return sessionLock != nullptr && sessionLock->previousSessionCrashed();
  }
  juce::String midiInputStatus() const { return midiStatus; }
  juce::String currentMidiInputDeviceId() const { return openMidiDeviceId; }
  juce::StringArray availableMidiInputNames() const;
  juce::StringArray availableMidiInputIds() const;
  juce::StringArray availableMidiOutputNames() const;
  juce::StringArray availableMidiOutputIds() const;
  juce::String currentMidiOutputDeviceId() const { return openMidiOutputDeviceId; }

  bool saveProject(juce::String& error);
  bool importLibraryFiles(const juce::StringArray& paths, juce::String& error);
  /** Importa recursivamente áudio de uma pasta para `media/imported`. */
  bool importLibraryFolder(const juce::File& folder, juce::String& error);
  /** Renomeia ficheiro na pasta media; actualiza cues que apontam para ele. */
  bool renameLibraryMedia(const juce::String& relativePath,
                          const juce::String& newBaseName,
                          juce::String& error);
  bool deleteLibraryMedia(const juce::String& relativePath, juce::String& error);
  bool deleteLibraryMediaBatch(const juce::StringArray& relativePaths, juce::String& error);
  bool duplicateLibraryMedia(const juce::String& relativePath, juce::String& error);
  bool duplicateLibraryMediaBatch(const juce::StringArray& relativePaths, juce::String& error);
  /**
   * Substitui o ficheiro na biblioteca: copia `replacement` para o caminho do
   * `relativePath` (mesmo nome relativo) e actualiza metadados via rescan.
   * As cues que já apontam para `relativePath` mantêm o path.
   */
  bool replaceLibraryMedia(const juce::String& relativePath,
                           const juce::File& replacement,
                           juce::String& error);
  bool configureOutput(const juce::String& busId, const juce::String& name,
                       const juce::String& endpoint, const juce::String& device,
                       int leftChannel, int rightChannel, juce::String& error);
  bool addOutputEffect(const juce::String& busId, const juce::String& path,
                       const juce::String& name, juce::String& error);
  bool removeOutputEffect(const juce::String& busId, int effectIndex, juce::String& error);
  bool setOutputEffectEnabled(const juce::String& busId, int effectIndex, bool enabled, juce::String& error);
  /** delta = -1 sobe na cadeia, +1 desce. */
  bool moveOutputEffect(const juce::String& busId, int effectIndex, int delta, juce::String& error);
  /** Copia stateXml das instâncias carregadas para o projecto (antes de guardar). */
  void captureOutputEffectStates();
  /** Guarda só o ficheiro de projecto (sem copiar media). */
  bool saveProjectToFile(const juce::File& file, juce::String& error);
  /**
   * Guarda projecto + biblioteca numa pasta (media/ + caminhos relativos).
   * asZip=true cria também um .zip ao lado da pasta.
   */
  bool saveProjectWithLibrary(const juce::File& packageRootOrFile,
                              bool asZip,
                              juce::String& error);
  /** Media de áudio em falta no projecto actual (após abrir). */
  std::vector<cuedeck::persistence::MissingMediaEntry> missingAudioMedia() const;
  /** Substitui o ficheiro de uma cue em falta; marca dirty. */
  bool resolveMissingCueMedia(const juce::String& cueId,
                              const juce::File& replacement,
                              juce::String& error);
  bool loadProject(juce::String& error);
  /** Reabre a partir de .bak1–.bak3 junto do projecto. Sem autoplay. */
  bool restoreProjectFromBackup(juce::String& error);
  /** Carrega um caminho absoluto da lista de recentes. Sem autoplay. */
  bool loadProjectFromFile(const juce::File& file, juce::String& error);
  /** Substitui a sessão pelo projecto demo (sem autoplay). Bloqueado em Espetáculo. */
  bool resetToDemoProject(juce::String& error);
  /** Projecto vazio (só buses). Sem autoplay. Bloqueado em Espetáculo. */
  bool resetToBlankProject(juce::String& error);
  const cuedeck::persistence::RecentProjectsStore& recentProjects() const noexcept { return recentStore; }
  void clearRecentProjects();
  /** Escreve diagnóstico local (sem telemetria). Devolve o caminho escrito. */
  bool exportDiagnostic(juce::File& outFile, juce::String& error);
  /** Folha de cues TSV em Documentos/CueDeck + área de transferência. */
  bool exportCueSheet(juce::File& outFile, juce::String& error);
  /** Mapa MIDI actual (note/cc/armStandby) em TSV + área de transferência. */
  bool exportMidiMap(juce::File& outFile, juce::String& error);
  /**
   * Religar cues Audio em falta pelo nome do ficheiro.
   * Procura em assets/demo (+ imported) e, se válido, também em extraSearchRoot.
   * Sem autoplay. Bloqueado em Espetáculo.
   */
  bool relinkMissingMedia(juce::String& error, const juce::File& extraSearchRoot = {});
  /** Captura gains actuais dos buses para um snapshot novo (só gains; sem plugins). */
  juce::String captureBusGainsSnapshot(const juce::String& name);
  /** Remove o último snapshot do projecto. Bloqueado em Espetáculo. */
  bool removeLastSnapshot(juce::String& error);
  /** Limpa childCueIds órfãos. Bloqueado em Espetáculo. */
  bool pruneOrphanChildren(juce::String& error);
  /** Apaga cue por id. Bloqueado em Espetáculo. Sem autoplay. */
  bool removeCue(const juce::String& cueId, juce::String& error);
  /** Duplica cue. Bloqueado em Espetáculo. Sem autoplay. */
  juce::String duplicateCue(const juce::String& cueId, juce::String& error);
  /** Insere cue Áudio vazia. Bloqueado em Espetáculo. Sem autoplay. */
  juce::String insertBlankAudioCue(juce::String& error);
  /** Insere cue Áudio vazia no índice absoluto. Bloqueado em Espetáculo. Sem autoplay. */
  juce::String insertBlankAudioCueAt(int insertAt, juce::String& error);
  /** Insere Wait (1 s por omissão). Bloqueado em Espetáculo. Sem autoplay. */
  juce::String insertWaitCue(juce::String& error, double durationSec = 1.0);
  /** Reordena cue (−1 sobe / +1 desce). Bloqueado em Espetáculo. */
  bool moveCue(const juce::String& cueId, int delta, juce::String& error);
  /** Move cue para índice absoluto. Bloqueado em Espetáculo. */
  bool moveCueToIndex(const juce::String& cueId, int newIndex, juce::String& error);
  /** Insere Marcador. Bloqueado em Espetáculo. */
  juce::String insertMarkerCue(juce::String& error);
  /** Cicla transição da cue. Bloqueado em Espetáculo. */
  bool cycleCueTransition(const juce::String& cueId, juce::String& error);
  /** Renumeração 01…N. Bloqueado em Espetáculo. */
  bool renumberCuesSequential(juce::String& error);
  /** Insere Group Parallel vazio. Bloqueado em Espetáculo. */
  juce::String insertGroupCue(juce::String& error);
  /** Insere Playlist vazia. Bloqueado em Espetáculo. */
  juce::String insertPlaylistCue(juce::String& error);
  /** Insere cue Snapshot (último snapshot se existir). Bloqueado em Espetáculo. */
  juce::String insertSnapshotCue(juce::String& error);
  /** Insere cue Fade PA. Bloqueado em Espetáculo. */
  juce::String insertFadeCue(juce::String& error);
  /** Insere MidiSend Note 36. Bloqueado em Espetáculo. */
  juce::String insertMidiSendCue(juce::String& error);
  /** Insere Timecode 01:00:00:00. Bloqueado em Espetáculo. */
  juce::String insertTimecodeCue(juce::String& error);
  /** Cue Stop (= StopAll no motor). Bloqueado em Espetáculo. */
  juce::String insertStopCue(juce::String& error);
  /** Cue Pause (= PauseAll). Bloqueado em Espetáculo. */
  juce::String insertPauseCue(juce::String& error);
  /** Cue Resume (= ResumeAll). Bloqueado em Espetáculo. */
  juce::String insertResumeCue(juce::String& error);
  /** Parallel ↔ Sequential no Group seleccionado. Bloqueado em Espetáculo. */
  bool cycleGroupMode(const juce::String& cueId, juce::String& error);
  /** Acrescenta childId ao Group/Playlist parentId. Bloqueado em Espetáculo. */
  bool appendCueChild(const juce::String& parentId, const juce::String& childId, juce::String& error);
  /** Remove childId do Group/Playlist parentId (cue continua na lista). Bloqueado em Espetáculo. */
  bool removeCueChild(const juce::String& parentId, const juce::String& childId, juce::String& error);
  bool playMediaRelative(const juce::String& relativePath,
                         const juce::String& busId,
                         const juce::String& voiceLabel,
                         juce::String& error,
                         double gainDb = 0.0,
                         const juce::String& voiceId = {},
                         bool loop = false);
  bool importAudioForSelectedCue(juce::String& error);
  bool assignFileToSelectedCue(const juce::File& source, juce::String& error);
  bool importAudioForPad(int padNumber, juce::String& error);
  /** Atribui um caminho relativo da biblioteca ao pad (Ensaio). */
  bool assignLibraryPathToPad(int padNumber, const juce::String& relativePath, juce::String& error);
  bool clearPadMedia(int padNumber, juce::String& error);
  bool updatePadMode(int padNumber, cuedeck::cues::PadMode mode, juce::String& error);
  bool updatePadLoop(int padNumber, bool loop, juce::String& error);
  bool updatePadName(int padNumber, const juce::String& name, juce::String& error);
  bool updatePadGainDb(int padNumber, double gainDb, juce::String& error);
  /** Dispara / solta pad (UI + remoto). Devolve false se skip (toggle stop) ou erro. */
  bool triggerPad(int padNumber, juce::String& error);
  void releasePad(int padNumber);
  /** Copia padBank → projecto e marca dirty. */
  void persistPads();
  /** Aplica pré-definições da app a uma cue áudio acabada de criar. */
  void applyNewCueDefaults(const juce::String& cueId);
  /** Aplica sample rate/buffer e reabre os slots do projecto (master + satélites). */
  bool applyAudioSettings(int sampleRate, int bufferSize, juce::String& error);
  /** Compat: grava o nome no slot master e chama applyAudioSettings. */
  bool applyAudioSettings(int sampleRate, int bufferSize,
                          const juce::String& deviceName, juce::String& error);

  /** Actualiza um slot (activar/nome/canais). Exactamente um master clock. Sem fallback. */
  bool configureDeviceSlot(int slotIndex,
                           bool enabled,
                           const juce::String& deviceName,
                           int openChannelCount,
                           juce::String& error);
  /** Marca o slot como master clock e reabre gestores na ordem correcta. */
  bool setMasterClockSlot(int slotIndex, juce::String& error);

  /** Abre a entrada MIDI pedida. Preferência gravada: sem substituir por outro dispositivo. */
  bool applyMidiInputDevice(const juce::String& deviceId,
                            const juce::String& deviceName,
                            juce::String& error);

  /** Abre a saída MIDI pedida para feedback. Sem substituir por outra porta. */
  bool applyMidiOutputDevice(const juce::String& deviceId,
                             const juce::String& deviceName,
                             juce::String& error);

  /** Lista bloqueios e avisos. Não abre dispositivos, não mostra diálogo e não toca. */
  PreflightResult runPreflight();

  /** Grava só o master PA por omissão. Não inclui LTC, click nem preview. */
  bool startMasterRecording(juce::String& error);
  void stopMasterRecording();
  void cancelMasterRecording();
  bool isMasterRecording() const noexcept;
  juce::String masterRecordingStatus() const;

  void tick(double deltaSec);

  /** Política de perda do lock LTC/MTC. Não altera o PA. */
  void setPrimaryClockLossPolicy(const juce::String& policyId);
  juce::String primaryClockLossPolicy() const;
  juce::String primaryClockLossStatus() const { return clockLossStatus; }

  /** Controlo remoto HTTP. Bind + URL/QR no IP escolhido (LAN por omissão). Sem autenticação. */
  bool startRemoteControl(const juce::String& bindAddress, juce::String& error);
  void stopRemoteControl();
  bool setRemoteControlBindAddress(const juce::String& bindAddress, juce::String& error);
  bool isRemoteControlRunning() const noexcept;
  juce::String remoteControlBindAddress() const;
  juce::StringArray remoteControlNetworkAddresses() const;
  int remoteControlPort() const noexcept;
  juce::String remoteControlUrl() const;
  /** URL público da vista de produção (sem token), ex. http://ip:8765/production */
  juce::String productionViewUrl() const;
  juce::String remoteControlStatusText() const;
  juce::Image remoteControlQrImage() const;
  juce::Image productionViewQrImage() const;
  /** Após alterar mensagens da página de produção (AppPreferences). */
  void bumpProductionPrefsRevision() noexcept;
  int remoteControlActiveClientCount() const;
  std::vector<cuedeck::remote::RemoteClientInfo> remoteControlClients() const;
  void blockRemoteClient(const juce::String& ip);
  void unblockRemoteClient(const juce::String& ip);
  juce::String remoteControlAccessToken() const;
  /** Regenera o token do URL/QR; links antigos passam a 404. */
  void regenerateRemoteControlAccessToken();

  /** Aplica Note On mapeados (Go/Stop/Panic/Pause). Velocity 0 e Note Off não disparam. */
  void handleMidiMessage(const juce::MidiMessage& message);

  /** Grava no projecto as ligações MIDI actuais (após Learn). */
  void persistMidiBindings();

  /** Preferências da app (auto-save, etc.). Fora do .cuedeck. */
  cuedeck::persistence::AppPreferences& preferences() noexcept { return appPreferences; }
  const cuedeck::persistence::AppPreferences& preferences() const noexcept { return appPreferences; }
  void setAutoSaveEnabled(bool enabled);
  void setAutoSaveIntervalMinutes(int minutes);
  void setMediaIngestMode(const juce::String& mode);
  bool isAutoSaveEnabled() const noexcept { return appPreferences.autoSaveEnabled; }
  int autoSaveIntervalMinutes() const noexcept { return appPreferences.autoSaveIntervalMinutes; }
  juce::String mediaIngestMode() const { return appPreferences.mediaIngestMode; }

  /** Histórico FIFO (máx. 10) em Local\CueDeck\history\. */
  std::vector<cuedeck::persistence::ProjectVersionHistory::Entry> projectVersionHistory() const;
  bool restoreProjectVersion(const juce::File& historyEntry, juce::String& error);

private:
  void maybeAutoSave(double deltaSec);
  void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& message) override;
  void openMidiInputFromPreference();
  bool openMidiInputById(const juce::String& deviceId,
                         const juce::String& deviceNameHint,
                         bool allowFirstAvailableFallback,
                         juce::String& error);
  void closeMidiInput();
  void openMidiOutputFromPreference();
  bool openMidiOutputById(const juce::String& deviceId,
                          const juce::String& deviceNameHint,
                          bool allowFirstAvailableFallback,
                          juce::String& error);
  void closeMidiOutput();
  void sendGoFeedback(const juce::MidiMessage& trigger, double hostTimeSec);
  juce::File resolveMedia(const juce::String& relativeOrAbsolute) const;
  bool chooseAndImport(juce::String& relativeOut, juce::String& error);
  void applyLoadedProjectState();
  void evaluateExternalClockLock(double hostSec);
  void wireRemoteControlHandlers();
  cuedeck::remote::RemoteStateSnapshot buildRemoteStateSnapshot() const;
  cuedeck::remote::RemoteCatalogPage buildRemoteCatalogPage(int offset, int limit) const;
  cuedeck::remote::RemoteProductionSnapshot buildRemoteProductionSnapshot() const;
  juce::String handleRemoteCommand(const juce::String& command, const juce::var& payload);
  void bumpRemoteProjectRevision();
  void ensureRemoteSessionId();

  std::unique_ptr<SessionLock> sessionLock;
  cuedeck::remote::RemoteHttpServer remoteServer;
  cuedeck::remote::RemoteControlApi remoteApi;
  juce::String remoteBindAddressPreference;
  juce::String remoteSessionId;
  juce::int64 remoteProjectRevision { 1 };
  juce::int64 remoteStandbyRevision { 1 };
  juce::int64 remoteCatalogRevision { 1 };
  mutable juce::String lastRemoteStandbyId;
  std::vector<juce::String> remoteGeneralPauseCueIds;
  bool remoteGeneralPauseActive { false };
  mutable juce::String remoteQrUrlCache;
  mutable juce::Image remoteQrCache;
  mutable juce::String productionQrUrlCache;
  mutable juce::Image productionQrCache;
  juce::int64 remoteProductionPrefsRevision { 1 };
  static constexpr int kRemoteControlPort = 8765;
  cuedeck::persistence::ProjectStore projectStore;
  cuedeck::persistence::RecentProjectsStore recentStore;
  cuedeck::persistence::AppPreferences appPreferences;
  double autoSaveAccumSec = 0.0;
  cuedeck::audio::AudioEngine audioEngine;
  cuedeck::cues::CueScheduler scheduler;
  cuedeck::cues::PadBank padBank;
  cuedeck::control::CommandDispatcher commands;
  cuedeck::plugins::PluginHostController pluginHost;
  cuedeck::media::MediaLibrary mediaLibrary;
  cuedeck::control::TimecodeClock tcClock;
  cuedeck::control::MidiCommandRouter midiRouter;
  cuedeck::control::MidiClockReceiver midiClockIn;
  cuedeck::control::MidiClockTransmitter midiClockTx;
  cuedeck::control::MtcQuarterFrameDecoder mtcDecoder;
  cuedeck::control::MscCommandDecoder mscDecoder;
  cuedeck::control::MmcCommandDecoder mmcDecoder;
  cuedeck::control::MidiLoopGuard midiLoopGuard;
  cuedeck::platform::WindowsSleepGuard sleepGuard;
  std::unique_ptr<juce::MidiInput> midiInput;
  std::unique_ptr<juce::MidiOutput> midiOutput;
  juce::String midiStatus;
  juce::String midiOutputStatus;
  juce::String openMidiDeviceId;
  juce::String openMidiOutputDeviceId;
  std::atomic<bool> midiDispatchEnabled { false };
  bool midiFeedbackEnabled { true }; // Thru continua desligado; só eco de estado.

  AppView view { AppView::Cues };
  SessionMode sessionMode { SessionMode::Ensaio };
  juce::File demoWav;
  juce::File demoProject;
  juce::File mediaRoot;
  juce::String statusMessage;
  juce::String remoteShowStopwatch;
  bool showStopwatchStarted { false };
  bool showStopwatchPaused { false };
  double showStopwatchAccumSec { 0.0 };
  double showStopwatchLastTickSec { 0.0 };
  /** Geração de play já consumida — próximo GO aceite (gen > arm) inicia o relógio (Ensaio/Espetáculo). */
  std::uint64_t showStopwatchArmGeneration { 0 };
  juce::String clockLossStatus;
  double lastExternalTcHostSec { -1.0 };
  bool externalTcLocked { false };
};
}

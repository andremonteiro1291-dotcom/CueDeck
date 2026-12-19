#pragma once

#include "audio/AudioEditModel.h"
#include "cues/PadBank.h"

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

#include <optional>
#include <vector>

namespace cuedeck::persistence
{
/** Marca de ensaio dentro de uma cue de áudio (tempo na timeline editada / região). */
struct RehearsalMark
{
  juce::String id;
  juce::String name;
  double timeSec = 0.0;
  bool warnInShow = false;
  double warnAheadSec = 0.0;
};

struct BusSend
{
  juce::String busId;
  double gainDb = 0.0;
};

/** Host-side snapshot of an IEditController parameter (paramId / value). */
struct PluginParameter
{
  juce::String paramId;
  juce::String value;
};

/** One VST3 insert on a CueDeck master bus (host view of IComponent + IAudioProcessor). */
struct PluginDefinition
{
  juce::String id;
  juce::String name;
  juce::String pluginIdentifier; // absolute .vst3 path (host module path)
  /** Preset/estado VST3 embutido no .cuedeck (Base64 IComponent) — não ficheiro à parte. */
  juce::String stateXml;
  bool enabled = true;           // host insert bypass (not the plug-in kIsBypass parameter)
};

/** Ordered host insert chain for a bus or cue. */
struct PluginChain
{
  std::vector<PluginDefinition> plugins;
};

struct CueDefinition
{
  juce::String id;
  juce::String number;
  juce::String name;
  juce::String type { "Audio" };
  juce::String mediaPath;
  juce::String colourHex { "39BFD0" };
  /** Nota de ensaio/show (não afecta o GO). */
  juce::String notes;
  double durationSec = 30.0;
  double startSec = 0.0;
  double endSec = 0.0;
  /** Trim do utilizador (slider). Omissão 0. */
  double gainDb = 0.0;
  /**
   * Offset de normalização LUFS (não destrutivo). Omissão 0 / ausente no JSON.
   * Ganho efectivo no GO = gainDb + normalizeOffsetDb.
   */
  double normalizeOffsetDb = 0.0;
  double fadeInSec = 0.0;
  double fadeOutSec = 0.0;
  double fadeSec = 0.0;
  bool loop = false;
  /**
   * No GO de áudio: faz fade-out das cues da lista já a tocar e entra com crossfade.
   * Omissão / projectos antigos = false. Pads e PREVIEW não são afectados.
   */
  bool stopPreviousOnGo = false;
  /** false = saltada na navegação standby e no GO. Ausente no JSON = true. */
  bool enabled = true;
  juce::String transition { "Manual" };
  /** Atraso de entrada para transition=Time (Continue com espera). Omissão 0 = Continue. */
  double entryDelaySec = 0.0;
  std::vector<BusSend> busSends;
  /** Cadeia VST3 persistida nesta cue (host inserts; processamento por cue ainda não aplicado). */
  PluginChain pluginChain;
  /** Filhos de um Group, na ordem do grupo. Ausente no JSON = vazio. */
  std::vector<juce::String> childCueIds;
  /** Parallel dispara os filhos juntos. Sequential dispara o primeiro e encadeia o resto. Ausente no JSON = Parallel. */
  juce::String groupMode { "Parallel" };
  /** Edição não destrutiva opcional (schema 2 — campo omitido = sem edição). */
  std::optional<cuedeck::audio::AudioEditDocument> audioEdit;
  /** Marcas de ensaio (tempo interno). Ausente no JSON = vazio. */
  std::vector<RehearsalMark> rehearsalMarks;
};

struct BusDefinition
{
  juce::String id;
  juce::String name;
  juce::String role;
  double gainDb = 0.0;
  bool muted = false;
  bool solo = false;
  juce::String deviceLabel { "WASAPI default" };
  juce::String accentHex { "54C78A" };
  /** Host insert chain (VST3 IAudioProcessor order) for this master bus. */
  PluginChain pluginChain;
  /** Limitador de master (teto pós-fader + insert ZL opcional). */
  bool masterLimiterEnabled = false;
  /** Tecto do limitador em dBTP (omissão −1). */
  double masterLimiterCeilingDb = -1.0;
};

struct RoutingEntry
{
  juce::String busId;
  juce::String deviceEndpointId;
  juce::String deviceLabel;
  std::vector<int> channels;
};

/** Slot de dispositivo físico (até 4). Exactamente um deve ter isMasterClock. */
struct DeviceSlotDefinition
{
  juce::String id; // "dev.slot.0" … "dev.slot.3"
  juce::String deviceName;
  bool enabled = false;
  bool isMasterClock = false;
  /** Canais de saída a pedir na abertura (0 = usar todos os reportados / omissão). */
  int openChannelCount = 0;
};

/** Tecto de produto: 4 placas. */
inline constexpr int kMaxDeviceSlots = 4;

inline juce::String deviceSlotId(int index)
{
  return "dev.slot." + juce::String(index);
}

/** Normaliza IDs legados para slots. masterSlotIndex tipicamente 0. */
juce::String migrateEndpointId(const juce::String& endpointId, int masterSlotIndex = 0);

/** Ligação MIDI persistida. kind: note | cc | armStandby. command: Go|StopAll|Panic|PauseAll. */
struct MidiBinding
{
  juce::String kind { "note" };
  int number = 0;
  int channel = 0;
  juce::String command { "Go" };
};

/** Snapshot mínimo: só gains de bus (sem plugins nesta fase). */
struct BusGainSnapshot
{
  juce::String busId;
  double gainDb = 0.0;
};

struct SnapshotDefinition
{
  juce::String id;
  juce::String name;
  std::vector<BusGainSnapshot> busGains;
};

/** Estado da janela / painéis (também espelhado por máquina em AppData). */
struct UiWindowState
{
  bool present = false;
  int layoutVersion = 2;
  bool playbackOpen = false;
  bool libraryOpen = false;
  bool inspectorOpen = true;
  bool mixerOpen = false;
  int libraryWidth = 240;
  /** Biblioteca empilhada (layout estreito). */
  int libraryHeight = 200;
  int inspectorWidth = 360;
  int mixerHeight = 236;
  int windowX = -1;
  int windowY = -1;
  int windowW = 1440;
  int windowH = 900;
  bool windowMaximised = false;
};

/** Versão actual do JSON do projecto (.cuedeck / .json). Incrementar só com migração. */
inline constexpr int kProjectSchemaCurrent = 2;
/** Versão mínima que esta app ainda consegue migrar para a frente. */
inline constexpr int kProjectSchemaMinSupported = 1;

struct Project
{
  int schemaVersion = kProjectSchemaCurrent;
  juce::String id;
  juce::String name;
  int sampleRate = 48000;
  int bufferSize = 256;
  /** Opcional no JSON; se present=false ao abrir, usa estado por máquina. */
  UiWindowState windowState;
  /** Até 4 slots; o master clock é o relógio do motor. */
  std::vector<DeviceSlotDefinition> deviceSlots;
  /** Fade de omissão do Stop All (segundos). 0 = ~100 ms no dispatcher. */
  double stopAllFadeSec = 0.1;
  /** Preferência de perfil: identificador JUCE da entrada MIDI. Vazio = sem preferência gravada. */
  juce::String midiInputDeviceId;
  /** Nome legível da entrada MIDI preferida (só para UI e diagnósticos). */
  juce::String midiInputDeviceName;
  /** Preferência de perfil: saída MIDI para feedback. Vazio = sem preferência. */
  juce::String midiOutputDeviceId;
  juce::String midiOutputDeviceName;
  /** Clock OUT armado no perfil. Omissão = false (não emite). */
  bool midiClockOutEnabled = false;
  double midiClockOutBpm = 120.0;
  /**
   * Perda do lock LTC/MTC externo: StopAll | ContinueInternal.
   * Omissão = ContinueInternal (não para cues manuais).
   */
  juce::String primaryClockLossPolicy { "ContinueInternal" };
  /** Bindings MIDI do perfil. Vazio no JSON = usar defaults de fábrica. */
  std::vector<MidiBinding> midiBindings;
  std::vector<CueDefinition> cues;
  std::vector<BusDefinition> buses;
  std::vector<RoutingEntry> routing;
  std::vector<SnapshotDefinition> snapshots;
  /** Pads do projecto. Ausente no JSON = grelha demo / vazia conforme o carregamento. */
  std::vector<cuedeck::cues::PadDefinition> pads;
};

class ProjectStore
{
public:
  static Project makeDemoProject();
  /** Projecto vazio: buses/routing de fábrica, sem cues nem snapshots. */
  static Project makeBlankProject();

  void setProject(Project project);
  /** Nome do espectáculo no JSON (não é o nome do ficheiro). */
  bool setProjectName(const juce::String& name);
  Project& getProjectMutable() noexcept { return project; }
  const Project& getProject() const noexcept { return project; }
  bool isDirty() const noexcept { return dirty; }
  void markDirty() noexcept { dirty = true; }
  void clearDirty() noexcept { dirty = false; }

  /** Guarda com escrita temporária + substituição e backups .bak1–.bak3. */
  bool saveToFile(const juce::File& file, juce::String& error);
  bool loadFromFile(const juce::File& file, juce::String& error);
  /** Carrega o backup mais recente (.bak1, depois .bak2, .bak3). */
  bool restoreFromLatestBackup(const juce::File& file, juce::String& error);

  juce::var toVar() const;
  /**
   * Carrega JSON do projecto. Projectos com schema ≤ actual são migrados para
   * kProjectSchemaCurrent. Schema > actual é rejeitado (app demasiado antiga).
   * Se houve migração, isDirty() fica true e lastLoadMigratedFromSchema() > 0.
   */
  bool fromVar(const juce::var& root, juce::String& error);

  /** Schema do ficheiro antes da migração (0 = sem migração nesta carga). */
  int lastLoadMigratedFromSchema() const noexcept { return lastLoadFromSchema; }

  bool updateSelectedCueGainFade(const juce::String& cueId, double gainDb, double fadeSec);
  bool updateCueRegion(const juce::String& cueId,
                       double startSec,
                       double endSec,
                       double fadeInSec,
                       double fadeOutSec,
                       bool loop,
                       const juce::String& transition,
                       double entryDelaySec = 0.0);
  bool updateCueOutput(const juce::String& cueId, const juce::String& busId);

  /** Actualiza o nome do cue e marca o projecto como modificado.
      Devolve false se o id ou o nome estiverem vazios, ou se o cue não existir. */
  bool renameCue(const juce::String& cueId, const juce::String& newName);

  /** Actualiza o número da cue (MSC Q_number). Vazio não é aceite. */
  bool updateCueNumber(const juce::String& cueId, const juce::String& newNumber);

  /** Cor da cue na lista (RRGGBB, sem #). Vazio rejeitado. */
  bool updateCueColour(const juce::String& cueId, const juce::String& colourHex);

  /** Notas de ensaio/show. String vazia é permitida (limpar). */
  bool updateCueNotes(const juce::String& cueId, const juce::String& notes);

  /** Substitui os filhos de um Group. Devolve false se o grupo não existir. */
  bool updateCueChildren(const juce::String& groupId,
                         const std::vector<juce::String>& childIds);

  /** Actualiza a duração de uma cue (Wait ou metadados de Audio). */
  bool updateCueDuration(const juce::String& cueId, double durationSec);

  /** Actualiza mediaPath (MidiSend/Timecode/Snapshot id, ou path relativo). */
  bool updateCueMediaPath(const juce::String& cueId, const juce::String& mediaPath);

  /** GO replace + crossfade: parar cues da lista anteriores ao disparar esta. */
  bool updateCueStopPreviousOnGo(const juce::String& cueId, bool stopPreviousOnGo);

  /** Cue activa (false = saltada no standby / GO). */
  bool updateCueEnabled(const juce::String& cueId, bool enabled);

  /** Substitui a edição de áudio da cue (optional vazio remove). */
  bool updateCueAudioEdit(const juce::String& cueId,
                          const std::optional<cuedeck::audio::AudioEditDocument>& edit);

  /** Substitui marcas de ensaio da cue. */
  bool updateCueRehearsalMarks(const juce::String& cueId,
                              const std::vector<RehearsalMark>& marks);

  /** Actualiza ganho da cue (ex. normalização LUFS estimada). */
  bool updateCueGainDb(const juce::String& cueId, double gainDb);
  /**
   * Aplica normalização não destrutiva: grava offset LUFS e põe gainDb a 0.
   * Não altera busSends (saídas / envios ficam independentes).
   */
  bool applyCueNormalizeOffset(const juce::String& cueId, double normalizeOffsetDb);
  /** Remove só o offset de normalização; preserva o gainDb (trim do utilizador). */
  bool clearCueNormalizeOffset(const juce::String& cueId);

  /**
   * Captura ou actualiza um snapshot com os gains actuais dos buses.
   * Se id estiver vazio, gera um UUID. Devolve o id final; vazio se name vazio.
   */
  juce::String captureBusGainsSnapshot(const juce::String& id, const juce::String& name);

  /** Remove snapshot por id. Cue Snapshot que apontava para ele fica com mediaPath vazio. */
  bool removeSnapshot(const juce::String& snapshotId);

  /** Remove childCueIds que já não existem. Devolve quantas referências foram limpas. */
  int pruneOrphanChildren();

  /** Remove a cue e limpa referências em childCueIds. Devolve false se id em falta. */
  bool removeCue(const juce::String& cueId);

  /** Duplica a cue (novo id/número). Devolve o novo id ou String vazia. */
  juce::String duplicateCue(const juce::String& cueId);

  /** Insere cue Áudio vazia após a seleccionada (ou no fim). Devolve o novo id. */
  juce::String insertBlankAudioCue(int afterIndex);
  /** Insere cue Áudio vazia no índice absoluto (0…size). */
  juce::String insertBlankAudioCueAt(int insertAt);
  /** Insere Wait com duração em segundos (mínimo 0). Devolve o novo id. */
  juce::String insertWaitCue(int afterIndex, double durationSec);

  /** Reordena a cue um passo (−1 sobe, +1 desce). Devolve false se não mexeu. */
  bool moveCue(const juce::String& cueId, int delta);
  /** Move a cue para o índice absoluto (0…N-1). Devolve false se não mexeu. */
  bool moveCueToIndex(const juce::String& cueId, int newIndex);

  /** Insere Marcador/Note após a selecção. Devolve o novo id. */
  juce::String insertMarkerCue(int afterIndex);

  /** Cicla Manual → AutoContinue → AutoFollow → Manual. */
  bool cycleCueTransition(const juce::String& cueId);

  /** Renumeração sequencial 01…N pela ordem actual da lista. */
  void renumberCuesSequential();

  /** Insere Group vazio (Parallel). Devolve o novo id. */
  juce::String insertGroupCue(int afterIndex);
  /** Insere Playlist vazia. Devolve o novo id. */
  juce::String insertPlaylistCue(int afterIndex);
  /** Insere cue Snapshot; mediaPath = último snapshot se existir. */
  juce::String insertSnapshotCue(int afterIndex);
  /** Insere cue Fade (PA −6 dB / 1 s por omissão). */
  juce::String insertFadeCue(int afterIndex);
  /** Insere MidiSend Note 36 ch1 (GO echo). */
  juce::String insertMidiSendCue(int afterIndex);
  /** Insere Timecode 01:00:00:00. */
  juce::String insertTimecodeCue(int afterIndex);
  /** Insere cue Stop (StopAll no motor). */
  juce::String insertStopCue(int afterIndex);
  /** Insere cue Pause (PauseAll no motor). */
  juce::String insertPauseCue(int afterIndex);
  /** Insere cue Resume (ResumeAll no motor). */
  juce::String insertResumeCue(int afterIndex);

  /** Alterna Group Parallel ↔ Sequential (nunca Stems aqui). */
  bool cycleGroupMode(const juce::String& cueId);

private:
  /** Aplica um passo de migração (fromVersion → fromVersion+1). */
  static bool migrateSchemaStep(Project& p, int fromVersion, juce::String& error);

  Project project;
  bool dirty = false;
  int lastLoadFromSchema = 0;
};
}

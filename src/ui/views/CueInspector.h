#pragma once

#include "app/Utf8.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include "persistence/ProjectStore.h"
#include "ui/CueEntryMode.h"
#include "ui/views/WaveformRegionWindow.h"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace cuedeck::ui
{
/** Painel de detalhe do cue seleccionado: nome, waveform, região, fades, loop, ganho, saída e envios. */
class CueInspector final : public juce::Component,
                             public juce::FileDragAndDropTarget,
                             public juce::DragAndDropTarget
{
public:
  CueInspector();
  ~CueInspector() override;

  void paint(juce::Graphics& g) override;
  void resized() override;
  bool isInterestedInFileDrag(const juce::StringArray& files) override;
  void filesDropped(const juce::StringArray& files, int x, int y) override;
  bool isInterestedInDragSource(const SourceDetails& dragSourceDetails) override;
  void itemDropped(const SourceDetails& dragSourceDetails) override;

  /** Actualiza o inspector; nullptr limpa o painel. */
  void setCue(const cuedeck::persistence::CueDefinition* cue);
  /** Playhead na onda da cue seleccionada (posição no ficheiro). */
  void setPlayhead(double positionSec, bool visible);
  /** Em Espetáculo: cabeçalho lembra edição limitada (bloqueios no AppSession). */
  void setShowLockedHint(bool locked);

  void setOutputBuses(const std::vector<cuedeck::persistence::BusDefinition>& buses);
  std::function<void(const juce::String&, const std::vector<cuedeck::persistence::BusSend>&)> onSendsChanged;

  /**
   * Altura mínima para mostrar o inspector sem cortar controlos.
   * A vista de cues mete o painel num viewport.
   */
  int preferredContentHeight() const;

  std::function<void(const juce::String& cueId, const juce::String& newName)> onNameChanged;
  /** Número da cue (MSC Q_number). Bloqueio Espetáculo no AppSession/UI. */
  std::function<void(const juce::String& cueId, const juce::String& newNumber)> onNumberChanged;
  /** Cor RRGGBB da lista. Bloqueio Espetáculo no AppSession/UI. */
  std::function<void(const juce::String& cueId, const juce::String& colourHex)> onColourChanged;
  /** Notas de ensaio/show. Bloqueio Espetáculo no AppSession/UI. */
  std::function<void(const juce::String& cueId, const juce::String& notes)> onNotesChanged;
  std::function<void(const juce::String& cueId, double gainDb, double fadeSec)> onGainFadeChanged;
  /** Início do arrasto do ganho/fade — para um único snapshot de undo. */
  std::function<void(const juce::String& cueId)> onGainFadeGestureBegin;
  std::function<void(const juce::File& file)> onFileDropped;
  /** Caminho relativo/absoluto arrastado da Biblioteca. */
  std::function<void(const juce::String& path)> onLibraryPathDropped;
  /** Duplo clique em «ficheiro em falta» / zona sem média. */
  std::function<void()> onRequestAssignMedia;

  /** Região de reprodução. endSec 0 = até ao fim.
      transition (entrada): Manual=GO, AutoContinue, AutoFollow, Time (+ entryDelaySec). */
  std::function<void(const juce::String& cueId,
                     double startSec,
                     double endSec,
                     double fadeInSec,
                     double fadeOutSec,
                     bool loop,
                     const juce::String& transition,
                     double entryDelaySec)> onRegionChanged;

  /** Grupo: lista completa de ids dos filhos, por esta ordem. */
  std::function<void(const juce::String& groupId, const std::vector<juce::String>& childIds)> onGroupChildrenChanged;

  /** Modo do grupo: "Parallel" (omissão), "Sequential" ou "Stems".
      Stems só fica gravado; a interface não afirma que toca. */
  std::function<void(const juce::String& cueId, const juce::String& mode)> onGroupModeChanged;

  /** Duração da acção de uma cue Wait, em segundos. */
  std::function<void(const juce::String& cueId, double durationSec)> onDurationChanged;
  /** mediaPath de MidiSend / Timecode / Snapshot (texto). */
  std::function<void(const juce::String& cueId, const juce::String& mediaPath)> onMediaPathChanged;
  /** GO replace: parar cues da lista anteriores ao disparar esta. */
  std::function<void(const juce::String& cueId, bool stopPreviousOnGo)> onStopPreviousOnGoChanged;
  /** Cue activa (false = saltada no standby / GO). */
  std::function<void(const juce::String& cueId, bool enabled)> onEnabledChanged;

  /** Abrir editor de áudio da cue actual. */
  std::function<void()> onEditAudio;
  /** Adicionar marca de ensaio (nome + tempo actual da região / 0). */
  std::function<void(const juce::String& cueId, const juce::String& name, double timeSec)> onAddRehearsalMark;
  /** Ensaiar a partir da marca seleccionada (override temporário). */
  std::function<void(const juce::String& cueId, double timeSec)> onRehearseFromMark;
  /** Analisar loudness (estimativa) da media da cue. */
  std::function<void()> onAnalyseLoudness;
  /** Remove o offset de normalização (preserva gainDb). */
  std::function<void(const juce::String& cueId)> onClearNormalizeOffset;
  /** Bypass da cadeia de plugins da cue. */
  std::function<void(const juce::String& cueId, bool bypassAll)> onCueEqBypassChanged;

  /** Estado do fluxo Analisar/Normalizar (visível no separador Áudio). */
  void setAnalyseStatus(const juce::String& text, bool busy = false);
  /** Actualiza o badge «Normalizado · trim …» a partir de current. */
  void updateNormalizeTrimLabel();

  /** Catálogo para mostrar número e nome dos filhos. */
  void setCatalogue(const std::vector<cuedeck::persistence::CueDefinition>& cues);

  /**
   * Cue que o botão «Adicionar cue seleccionada ao grupo» vai meter no grupo.
   * É outra cue, não o próprio grupo.
   */
  void setCandidateMember(const juce::String& cueId, const juce::String& label);

private:
  friend struct CueInteractionTestAccess;
  int inspectorTab = 0;
  bool layingOut = false;
  juce::TextButton generalTab, audioTab, outputsTab, notesTab;
  juce::Label tabEmptyLabel;
  void syncSends();
  void commitSends();
  std::vector<cuedeck::persistence::BusDefinition> outputBuses;
  juce::OwnedArray<juce::ToggleButton> sendButtons;
  juce::OwnedArray<juce::Slider> sendGains;
  bool showLocked = false;
  /** Picos reais do ficheiro da cue. A leitura corre fora da thread de mensagens. */
  class WaveformPanel final : public juce::Component,
                              private juce::Thread,
                              private juce::Timer
  {
  public:
    WaveformPanel();
    ~WaveformPanel() override;

    /**
     * hasCue false limpa o painel.
     * Ficheiro ausente ou ilegível mostra «ficheiro em falta», sem onda sintética.
     * startSec/endSec marcam a região; endSec 0 é até ao fim.
     */
    void setMedia(const juce::String& mediaPath, double startSec, double endSec, bool hasCue);
    /** Actualiza só a região visível (sem recarregar picos). */
    void setRegion(double newStartSec, double newEndSec);
    /** Posição de reprodução na onda (segundos no ficheiro); <0 esconde o playhead. */
    void setPlayheadSec(double positionSec, bool visible);
    void setEditable(bool canEdit) noexcept { editable = canEdit; }
    /** True enquanto o utilizador arrasta IN/OUT — o refresh não pode repor a região. */
    bool isRegionDragInProgress() const noexcept { return regionDragHeld; }

    void paint(juce::Graphics& g) override;
    void mouseDoubleClick(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;
    void mouseMove(const juce::MouseEvent& event) override;

    std::function<void()> onActivateMissingFile;
    /** Arrasto de início/fim na onda; finished=true no mouseUp. */
    std::function<void(double startSec, double endSec, bool finished)> onRegionEdited;

  private:
    void run() override;
    void timerCallback() override;
    juce::Rectangle<float> waveBounds() const;
    double secondsAtX(float x) const;
    float xAtSeconds(double sec) const;
    enum class DragKind { none, start, end };
    DragKind hitTestHandle(float x) const;

    juce::CriticalSection lock;
    juce::WaitableEvent workAvailable;

    juce::String requestedPath;
    int requestId = 0;

    std::vector<float> peakMin;
    std::vector<float> peakMax;
    double fileDurationSec = 0.0;
    double startSec = 0.0;
    double endSec = 0.0;
    double playheadSec = -1.0;
    float loadProgress = 0.0f; // 0..1 durante o decode dos picos
    bool playheadVisible = false;
    bool active = false;
    bool missing = false;
    bool loading = false;
    bool editable = true;
    DragKind dragKind = DragKind::none;
    bool regionDragHeld = false;
    juce::String loadedPath;
  };

  class CommitEditor final : public juce::TextEditor
  {
  public:
    std::function<void()> onCommit;
    void focusLost(juce::Component::FocusChangeType cause) override
    {
      if (onCommit) onCommit();
      juce::TextEditor::focusLost(cause);
    }
  };

  /** Commit síncrono. O onFocusLost do TextEditor é uma mensagem e o
      refresh a 15 Hz reporia o texto antes de gravar. */
  class SecondsField final : public juce::TextEditor
  {
  public:
    std::function<void()> onCommit;
    void focusLost(juce::Component::FocusChangeType cause) override;
    bool keyPressed(const juce::KeyPress& key) override;
  };

  class MemberRow final : public juce::Component
  {
  public:
    MemberRow();
    void resized() override;

    juce::Label title;
    juce::TextButton upButton;
    juce::TextButton downButton;
    juce::TextButton removeButton;
    juce::String childId;
  };

  /** Paleta fixa de cores de lista (clique = escolha). */
  class ColourSwatchBar final : public juce::Component,
                                 public juce::TooltipClient
  {
  public:
    ColourSwatchBar();
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    juce::String getTooltip() override;
    void setSelectedHex(const juce::String& hex);
    void setEnabledBar(bool enabled);

    std::function<void(const juce::String& colourHex)> onPick;

  private:
    juce::StringArray palette;
    juce::String selected;
    bool enabledBar { true };
  };

  void emitGainFade();
  /** Persiste a região. Se preciseStart/End forem dados, usam-se esses valores
   *  (onda / janela expandida) em vez do texto dos editores — e não dependem de
   *  `current` já ter sido actualizado (senão o early-return «unchanged» engolia o save). */
  void emitRegion(const double* preciseStart = nullptr, const double* preciseEnd = nullptr);
  void commitCueName();
  void commitCueNumber();
  void commitCueNotes();
  void commitMediaPath();
  void syncControlsFromCue(bool keepStartText = false,
                           bool keepEndText = false,
                           bool keepDurationText = false,
                           bool keepMediaPathText = false,
                           bool keepNotesText = false);
  void emitDuration();
  void rebuildGroupMembers();
  void publishGroupChildren(std::vector<juce::String> childIds);
  int groupBlockHeight() const;
  juce::String memberLabel(const juce::String& childId) const;
  void showTransition(const juce::String& key);
  juce::String transitionKey() const;
  bool dragInProgress() const;
  static juce::String formatDuration(double sec);
  static juce::String busIdToLabel(const juce::String& busId);

  juce::Label headerLabel;
  juce::Label nameLabel;
  CommitEditor numberEditor;
  CommitEditor nameEditor;
  juce::Label colourLabel;
  ColourSwatchBar colourBar;
  juce::Label notesLabel;
  CommitEditor notesEditor;
  juce::Label cueMetaLabel;
  juce::Label mediaLabel;
  CommitEditor mediaPathEditor;
  WaveformPanel waveform;
  juce::TextButton expandWaveformButton;
  std::unique_ptr<WaveformRegionWindow> regionWindow;
  void openExpandedWaveform();
  juce::Label regionLabel;
  juce::Label startLabel;
  SecondsField startEditor;
  juce::Label endLabel;
  SecondsField endEditor;
  juce::Label endHintLabel;
  juce::Label durationLabel;
  SecondsField durationEditor;
  juce::Label fadeInLabel;
  juce::Slider fadeInSlider;
  juce::Label fadeInValueLabel;
  juce::Label fadeLabel;
  juce::Slider fadeSlider;
  juce::Label fadeValueLabel;
  juce::ToggleButton loopToggle { "Loop" };
  juce::Label loopHelpLabel;
  juce::ToggleButton stopPreviousToggle;
  juce::ToggleButton enabledToggle;
  juce::TextButton editAudioButton;
  juce::TextButton analyseAudioButton;
  juce::Label analyseStatusLabel;
  juce::ToggleButton cueEqBypassToggle;
  juce::Label rehearsalLabel;
  juce::ComboBox rehearsalCombo;
  juce::TextButton addRehearsalButton;
  juce::TextButton rehearseFromButton;
  juce::Label transitionLabel;
  cue_entry::ComboBox transitionCombo;
  juce::Label transitionHelpLabel;
  juce::Label entryDelayLabel;
  SecondsField entryDelayEditor;
  juce::Label gainLabel;
  juce::Slider gainSlider;
  juce::Label gainValueLabel;
  /** Rótulo «Trim −6.0 dB» quando há offset de normalização. */
  juce::Label normalizeTrimLabel;
  juce::TextButton clearNormalizeButton;
  juce::Label outputLabel;
  juce::Label sendsLabel;
  juce::Label groupModeLabel;
  juce::ComboBox groupModeCombo;
  juce::Label groupModeWarnLabel;
  juce::Label typeHintLabel;
  juce::Label membersLabel;
  juce::Label emptyMembersLabel;
  juce::Label candidateLabel;
  juce::TextButton addMemberButton;
  juce::OwnedArray<MemberRow> memberRows;

  std::vector<cuedeck::persistence::CueDefinition> catalogue;
  juce::String candidateId;
  juce::String candidateText;
  bool showGroup = false;
  bool showGroupMode = false;
  bool showWait = false;
  bool showPathEditor = false;
  bool showTypeHint = false;
  bool audioRegionRelevant = true;

  std::optional<cuedeck::persistence::CueDefinition> current;
  bool suppressNotify = false;
  bool sliderHeld = false;
  bool emittingRegion = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CueInspector)
};
}

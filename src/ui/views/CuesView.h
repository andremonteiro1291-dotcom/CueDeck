#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "persistence/ProjectStore.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/**
 * Lista tabular de cues.
 * O clique em qualquer coluna seleciona; Preparar GO define a próxima cue.
 * Não dispara áudio.
 */
class CuesView final : public juce::Component,
                       public juce::FileDragAndDropTarget,
                       private juce::ListBoxModel,
                       private juce::KeyListener
{
public:
  CuesView();
  ~CuesView() override;

  void paint(juce::Graphics& g) override;
  void resized() override;
  void mouseMove(const juce::MouseEvent& e) override;
  void mouseDown(const juce::MouseEvent& e) override;
  void mouseDrag(const juce::MouseEvent& e) override;
  void mouseUp(const juce::MouseEvent& e) override;
  /** Carrega larguras preferidas (máquina). */
  void loadColumnWidths();
  void saveColumnWidths() const;
  bool isInterestedInFileDrag(const juce::StringArray& files) override;
  void filesDropped(const juce::StringArray& files, int x, int y) override;
  /** Drop de ficheiros do Explorador sobre a lista (cria/atribui cue). */
  std::function<void(int cueIndex, const juce::String& absolutePath)> onAssignExternalFile;

  /** Actualiza cues, índice seleccionado e vozes (estado e tempo restante). */
  void refresh(const std::vector<cuedeck::persistence::CueDefinition>& cues,
               int selectedIndex,
               const std::vector<cuedeck::audio::VoiceSnapshot>& voices);

  /** Linha em standby, distinta da selecção do inspector. -1 se não houver. */
  void setStandbyIndex(int index);
  void setOutputBuses(const std::vector<cuedeck::persistence::BusDefinition>& buses) { outputBuses = buses; }
  /** Em Espetáculo: título lembra operação de show (edição limitada). */
  void setShowLiveHint(bool liveShow);
  /** Scroll até à primeira cue a tocar, sem alterar standby/selecção. */
  void scrollToPlayingCueKeepStandby();
  /** true se alguma voz activa está fora da área visível da lista. */
  bool hasOffscreenPlayingCue(juce::String& outHint) const;

  std::function<void(int)> onCueSelected;
  /** Preparar GO não altera a seleção nem reproduz áudio. */
  std::function<void(int)> onArmStandby;
  /** Clique em «sem ficheiro» / «ficheiro em falta»: atribuir áudio à cue. */
  std::function<void(int)> onAssignMedia;
  /** Drop da Biblioteca sobre uma linha: atribuir ficheiro à cue existente. */
  std::function<void(int cueIndex, const juce::String& relativePath)> onAssignLibraryPath;
  /**
   * Drop da Biblioteca entre linhas / zona vazia: criar cue Áudio.
   * insertAt = índice absoluto na lista de cues do projecto (0…N).
   */
  std::function<void(int insertAt, const juce::String& relativePath)> onCreateCueFromLibraryPath;
  /** Delete/Backspace na lista: apaga a cue seleccionada (AppSession decide o bloqueio). */
  std::function<void(int)> onDeleteCue;
  /** Ctrl+D: duplica a cue seleccionada (AppSession decide o bloqueio). */
  std::function<void(int)> onDuplicateCue;
  std::function<void(int)> onRenameCue;
  std::function<void(int)> onPlayCue;
  std::function<void(int)> onPauseCue;
  std::function<void(int)> onStopCue;
  std::function<void(int)> onToggleLoop;
  /** Ctrl+N: nova cue Áudio vazia. */
  std::function<void()> onInsertBlankCue;
  /** Ctrl+W: nova Wait 1 s. */
  std::function<void()> onInsertWaitCue;
  /** Alt+Up/Down: reordenar (−1 / +1). */
  std::function<void(int row, int delta)> onMoveCue;
  /** Arrastar na lista: índice actual → índice de inserção (ProjectStore). */
  std::function<void(int cueIndex, int insertIndex)> onMoveCueToIndex;
  /** Ctrl+M: novo Marcador. */
  std::function<void()> onInsertMarkerCue;
  /** Ctrl+T: ciclar transição. */
  std::function<void(int row)> onCycleTransition;
  /** Ctrl+R: renumerar 01…N. */
  std::function<void()> onRenumberCues;
  /** Ctrl+G: novo Group Parallel. */
  std::function<void()> onInsertGroupCue;
  /** Ctrl+L: nova Playlist. */
  std::function<void()> onInsertPlaylistCue;
  /** Ctrl+Shift+S: nova cue Snapshot. */
  std::function<void()> onInsertSnapshotCue;
  /** Ctrl+Shift+F: nova cue Fade. */
  std::function<void()> onInsertFadeCue;
  /** Ctrl+Shift+M: nova cue MidiSend. */
  std::function<void()> onInsertMidiSendCue;
  /** Ctrl+Shift+C: nova cue Timecode. */
  std::function<void()> onInsertTimecodeCue;
  /** Ctrl+Shift+K: nova cue Stop All. */
  std::function<void()> onInsertStopCue;
  /** Ctrl+Alt+P: nova cue Pause All. */
  std::function<void()> onInsertPauseCue;
  /** Ctrl+Shift+U: nova cue Resume All. */
  std::function<void()> onInsertResumeCue;
  /** Ctrl+Shift+G: Parallel ↔ Sequential no Group. */
  std::function<void(int row)> onCycleGroupMode;
  /** Ctrl+Shift+A: acrescentar candidato ao Group/Playlist seleccionado. */
  std::function<void()> onAppendCandidateChild;
  /** Ctrl+Shift+X: remover candidato do Group/Playlist seleccionado. */
  std::function<void()> onRemoveCandidateChild;

private:
  friend struct CueInteractionTestAccess;
  void showCueMenu();
  void showCueMenuForIndex(int cueIndex, juce::Component* anchor);
  void updateActionState();
  juce::String listSignature;
  bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;
  bool keyStateChanged(bool, juce::Component*) override { return false; }
  int getNumRows() override;
  void paintListBoxItem(int rowNumber,
                        juce::Graphics& g,
                        int width,
                        int height,
                        bool rowIsSelected) override;
  juce::String getTooltipForRow(int row) override;
  void listBoxItemClicked(int row, const juce::MouseEvent&) override;
  void selectedRowsChanged(int lastRowSelected) override;
  juce::var getDragSourceDescription(const juce::SparseSet<int>& rowsToDescribe) override;
  bool mayDragToExternalWindows() const override;
  void prepareCue(int cueIndex);
  void rebuildVisibleRows();
  bool canReorderByDrag() const;
  static bool isCueReorderDrag(const juce::String& description);
  int cueIndexFromDragDescription(const juce::var& description) const;
  void handleCueReorderDrop(const juce::DragAndDropTarget::SourceDetails& details);
  void handleCueReorderDragMove(const juce::DragAndDropTarget::SourceDetails& details);
  void handleLibraryMediaDrop(const juce::DragAndDropTarget::SourceDetails& details);
  void handleLibraryMediaDragMove(const juce::DragAndDropTarget::SourceDetails& details);
  void paintCueReorderInsertLine(juce::Graphics& g) const;
  void paintLibraryAssignHighlight(juce::Graphics& g) const;
  /** true = atribuir à linha; false = criar (insert). insertAt/assignCueIndex preenchidos. */
  bool resolveLibraryDropTarget(juce::Point<int> listLocalPos,
                                int& outAssignCueIndex,
                                int& outCreateInsertAt) const;
  static bool isLibraryMediaDrag(const juce::String& description);
  static juce::String libraryPathFromDragDescription(const juce::String& description);
  int cueIndexForRow(int visibleRow) const;
  int rowForCueIndex(int cueIndex) const;

  struct ColumnLayout
  {
    int numX = 0, numW = 40;
    int typeX = 0, typeW = 78;
    int nameX = 0, nameW = 160;
    int stateX = 0, stateW = 150;
    int durX = 0, durW = 70;
    int remainX = 0, remainW = 70;
    int outX = 0, outW = 68;
    int transX = 0, transW = 108;
  };

  ColumnLayout layoutColumns(int width) const;
  void paintHeader(juce::Graphics& g, juce::Rectangle<int> area) const;
  juce::Rectangle<int> headerHitArea() const;
  /** Índice da divisória sob x local do header (0=após Nº …); -1 se nenhuma. */
  int resizeHandleAt(int xInHeader) const;
  enum class ResizeCol { Type, Name, State, Dur, Out };
  static juce::String formatDuration(double sec);
  static double remainingSeconds(const cuedeck::persistence::CueDefinition& cue,
                                 const cuedeck::audio::VoiceSnapshot* voice,
                                 bool playing);
  static juce::String transitionLabelFor(const cuedeck::persistence::CueDefinition& cue);
  juce::String outputLabelFor(const cuedeck::persistence::CueDefinition& cue);
  static juce::String typeLabelFor(const cuedeck::persistence::CueDefinition& cue);
  static juce::String fileWarningFor(const cuedeck::persistence::CueDefinition& cue);
  const cuedeck::audio::VoiceSnapshot* findVoiceForCue(const juce::String& cueName) const;

  juce::Label titleLabel, selectionLabel;
  juce::TextButton moreButton, prepareButton;
  juce::TextButton newButton, renameButton, duplicateButton;
  juce::TextButton playButton, pauseButton, stopButton;
  juce::TextButton loopButton;
  juce::TextEditor filterEditor;

  /** ListBox + alvo de drop para reordenar cues na mesma lista. */
  class ReorderListBox final : public juce::ListBox, public juce::DragAndDropTarget
  {
  public:
    ReorderListBox(const juce::String& name, juce::ListBoxModel* model)
      : juce::ListBox(name, model)
    {
    }

    std::function<bool(const juce::DragAndDropTarget::SourceDetails&)> onInterested;
    std::function<void(const juce::DragAndDropTarget::SourceDetails&)> onDropped;
    std::function<void(const juce::DragAndDropTarget::SourceDetails&)> onDragMove;
    std::function<void()> onDragExit;
    std::function<void(juce::Graphics&)> onPaintInsertLine;

    int dragInsertRow = -1;
    /** Linha visível a destacar para atribuir media (biblioteca); -1 = nenhum. */
    int dragAssignRow = -1;

    bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails& details) override
    {
      return onInterested != nullptr && onInterested(details);
    }

    void itemDropped(const juce::DragAndDropTarget::SourceDetails& details) override
    {
      dragInsertRow = -1;
      dragAssignRow = -1;
      repaint();
      if (onDropped)
        onDropped(details);
    }

    void itemDragMove(const juce::DragAndDropTarget::SourceDetails& details) override
    {
      if (onDragMove)
        onDragMove(details);
    }

    void itemDragExit(const juce::DragAndDropTarget::SourceDetails&) override
    {
      dragInsertRow = -1;
      dragAssignRow = -1;
      repaint();
      if (onDragExit)
        onDragExit();
    }

    void paintOverChildren(juce::Graphics& g) override
    {
      juce::ListBox::paintOverChildren(g);
      if (onPaintInsertLine)
        onPaintInsertLine(g);
    }
  };

  ReorderListBox list { "CuesView", this };

  std::vector<cuedeck::persistence::CueDefinition> cues;
  std::vector<int> visibleRows;
  std::vector<cuedeck::persistence::BusDefinition> outputBuses;
  std::vector<cuedeck::audio::VoiceSnapshot> voices;
  int selectedIndex = -1;
  int standbyIndex = -1;
  bool suppressCallback = false;
  bool liveShowHint = false;

  /** Larguras preferidas (px); Nome usa o resto no layout. */
  int prefTypeW = 68;
  int prefTransW = 120;
  int prefNameW = 200;
  int prefStateW = 120;
  int prefDurW = 72;
  int prefOutW = 100;
  int resizingHandle = -1;
  int resizeStartX = 0;
  int resizeStartWidth = 0;
  juce::Rectangle<int> lastHeaderBounds;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CuesView)
};
}

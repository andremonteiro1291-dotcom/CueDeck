#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "media/MediaLibrary.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/**
 * Painel esquerdo da janela de cues.
 * Lista ficheiros da biblioteca, filtra por nome e atribui o caminho relativo
 * à cue seleccionada. O clique na lista só selecciona — não reproduz áudio.
 */
class CueLibraryPanel final : public juce::Component,
                              public juce::FileDragAndDropTarget,
                              private juce::ListBoxModel
{
public:
  CueLibraryPanel();
  ~CueLibraryPanel() override;

  void paint(juce::Graphics& g) override;
  void resized() override;
  bool isInterestedInFileDrag(const juce::StringArray& files) override;
  void filesDropped(const juce::StringArray& files, int, int) override;
  std::function<void()> onImport;
  std::function<void(const juce::StringArray&)> onImportFiles;
  std::function<void(const juce::String&)> onCreateCue;

  /** Substitui a biblioteca visível e reaplica o filtro. Não dispara áudio. */
  void setEntries(const std::vector<cuedeck::media::MediaEntry>& entries);
  /** Em Espetáculo: atribuição de media bloqueada. */
  void setShowLockedHint(bool locked);
  void retranslate();

  /** Botão «Atribuir à cue»: recebe o relativePath da linha seleccionada. */
  std::function<void(const juce::String& path)> onAssign;

private:
  int getNumRows() override;
  void paintListBoxItem(int rowNumber,
                        juce::Graphics& g,
                        int width,
                        int height,
                        bool rowIsSelected) override;
  void listBoxItemClicked(int row, const juce::MouseEvent& event) override;
  void listBoxItemDoubleClicked(int row, const juce::MouseEvent& event) override;
  void selectedRowsChanged(int lastRowSelected) override;
  juce::var getDragSourceDescription(const juce::SparseSet<int>& rowsToDescribe) override;

  void applyFilter();
  void syncSelection();
  void updateAssignEnabled();
  void updateEmptyState();
  static bool matchesFileName(const cuedeck::media::MediaEntry& entry, const juce::String& query);
  static juce::String formatDuration(double sec);

  juce::Label titleLabel;
  juce::TextEditor searchBox;
  juce::TextButton assignButton;
  juce::TextButton importButton;
  juce::TextButton createButton;
  juce::Label emptyLabel;

  std::vector<cuedeck::media::MediaEntry> entries;
  std::vector<cuedeck::media::MediaEntry> visible;
  juce::String selectedPath;
  bool suppressSelection = false;
  bool showLocked = false;

  // Declarada por último: o modelo (esta classe) tem de sobreviver à ListBox.
  juce::ListBox list { "CueLibrary", this };

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CueLibraryPanel)
};
}

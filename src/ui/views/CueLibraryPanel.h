#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "media/MediaLibrary.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/**
 * Painel esquerdo da janela de cues.
 * Lista ficheiros da biblioteca, filtra por nome e gere media (importar,
 * renomear, duplicar, apagar, substituir). O clique na lista só selecciona —
 * não reproduz áudio.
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
  std::function<void()> onImportFolder;
  std::function<void(const juce::StringArray&)> onImportFiles;
  std::function<void(const juce::String&)> onCreateCue;
  std::function<void(const juce::String& relativePath)> onRenameMedia;
  std::function<void(const juce::StringArray& relativePaths)> onDeleteMedia;
  std::function<void(const juce::StringArray& relativePaths)> onDuplicateMedia;
  std::function<void(const juce::String& relativePath)> onRevealMedia;
  std::function<void(const juce::String& relativePath)> onReplaceMedia;
  std::function<void(const juce::String& relativePath)> onCopyPath;
  std::function<void(const juce::String& relativePath)> onShowProperties;
  /** Botão «Atribuir à cue»: recebe o relativePath da linha seleccionada. */
  std::function<void(const juce::String& path)> onAssign;
  /** Atribuir o ficheiro seleccionado ao pad em configuração (vista Pads). */
  std::function<void(const juce::String& path)> onAssignToPad;

  /** Substitui a biblioteca visível e reaplica o filtro. Não dispara áudio. */
  void setEntries(const std::vector<cuedeck::media::MediaEntry>& entries);
  /** Em Espetáculo: atribuição de media bloqueada. */
  void setShowLockedHint(bool locked);
  void retranslate();

  /** Caminho relativo da linha seleccionada (vazio se nenhuma). */
  juce::String getSelectedRelativePath() const { return selectedPath; }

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

  void showRowContextMenu(int row, juce::Point<int> screenPosition);
  void showMoreMenu();
  void populateActionMenu(juce::PopupMenu& menu, bool forToolbarMore) const;
  void handleMenuResult(int result);
  void applyFilter();
  void syncSelection();
  void updateActionEnabled();
  void updateEmptyState();
  void updatePropertiesStrip();
  juce::StringArray selectedPaths() const;
  const cuedeck::media::MediaEntry* findEntry(const juce::String& relativePath) const;
  static bool matchesFileName(const cuedeck::media::MediaEntry& entry, const juce::String& query);
  static juce::String formatDuration(double sec);
  void styleToolButton(juce::TextButton& button);

  juce::Label titleLabel;
  juce::TextEditor searchBox;
  juce::Label propsLabel;

  juce::TextButton importButton;
  juce::TextButton importFolderButton;
  juce::TextButton renameButton;
  juce::TextButton duplicateButton;
  juce::TextButton deleteButton;
  juce::TextButton revealButton;
  juce::TextButton moreButton;

  juce::TextButton assignButton;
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

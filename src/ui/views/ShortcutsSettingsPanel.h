#pragma once

#include "control/KeyBindingStore.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace cuedeck::ui
{
/** Painel Definições → Atalhos: pesquisa, captura, colisões, import/export. */
class ShortcutsSettingsPanel final : public juce::Component,
                                     private juce::ListBoxModel
{
public:
  ShortcutsSettingsPanel();
  ~ShortcutsSettingsPanel() override;

  void paint(juce::Graphics& g) override;
  void resized() override;

  void setStore(cuedeck::control::KeyBindingStore* store);
  void reload();

  std::function<void()> onBindingsChanged;

private:
  int getNumRows() override;
  void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected) override;
  void listBoxItemClicked(int row, const juce::MouseEvent&) override;
  void selectedRowsChanged(int lastRowSelected) override;

  void rebuildFilter();
  void captureSelected();
  void clearSelected();
  void resetSelected();
  void resetAll();
  void doExport();
  void doImport();
  void applyDraft();
  void cancelDraft();

  cuedeck::control::KeyBindingStore* store_ = nullptr;
  cuedeck::control::KeyBindingStore draft_;
  bool draftDirty_ = false;

  juce::TextEditor searchEditor;
  juce::ListBox list { "shortcuts", this };
  juce::Label hintLabel;
  juce::TextButton captureButton { "Capturar" };
  juce::TextButton clearButton { "Limpar" };
  juce::TextButton resetRowButton { "Repor" };
  juce::TextButton applyButton { "Aplicar" };
  juce::TextButton cancelButton { "Cancelar" };
  juce::TextButton resetAllButton { "Repor todos" };
  juce::TextButton exportButton { "Exportar JSON" };
  juce::TextButton importButton { "Importar JSON" };

  std::vector<juce::String> visibleIds;
  int capturingRow_ = -1;

  class CaptureOverlay;
  std::unique_ptr<CaptureOverlay> captureOverlay_;
};
}

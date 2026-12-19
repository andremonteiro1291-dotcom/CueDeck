#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "app/Utf8.h"

#include "persistence/ProjectStore.h"
#include "plugins/PluginCatalog.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Único sítio de configuração VST3: catálogo + cadeia IAudioProcessor do master seleccionado.
    Sample rate, dispositivos e patch ficam em Configurações → Áudio. */
class FxRackPanel final : public juce::Component
{
public:
  explicit FxRackPanel(cuedeck::plugins::PluginCatalog& catalog);
  ~FxRackPanel() override = default;

  std::function<void(const juce::String& busId, const juce::String& path, const juce::String& name)> onAddEffect;
  std::function<void(const juce::String& busId, int effectIndex)> onRemoveEffect;
  std::function<void(const juce::String& busId, int effectIndex)> onOpenEffect;
  std::function<void(const juce::String& busId, int effectIndex, bool enabled)> onBypassEffect;
  std::function<void(const juce::String& busId, int effectIndex, int delta)> onMoveEffect;
  std::function<void()> onToggleFloat;

  void setBus(const cuedeck::persistence::BusDefinition* bus);
  void setEffectsLocked(bool locked);
  void setFloating(bool floating);

  void paint(juce::Graphics& g) override;
  void resized() override;

private:
  class CatalogueModel final : public juce::ListBoxModel
  {
  public:
    explicit CatalogueModel(FxRackPanel& o) : owner(o) {}
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
  private:
    FxRackPanel& owner;
  };

  class ChainModel final : public juce::ListBoxModel
  {
  public:
    explicit ChainModel(FxRackPanel& o) : owner(o) {}
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
  private:
    FxRackPanel& owner;
  };

  void filterCatalogue();
  void refreshChainList();
  void rescanCatalogue();
  void addSelectedCatalogueEffect();
  void removeSelectedChainEffect();
  void openSelectedChainEffect();
  void toggleSelectedBypass();
  void moveSelectedChain(int delta);
  int selectedChainIndex() const;
  static juce::Font segoe(float height, int style = juce::Font::plain);

  cuedeck::plugins::PluginCatalog& catalog;
  cuedeck::persistence::BusDefinition currentBus;
  bool hasBus { false };
  bool effectsLocked { false };

  juce::Label titleLabel;
  juce::Label busLabel;
  juce::Label warningLabel;
  juce::Label catalogueHeading;
  juce::Label chainHeading;
  juce::Label browserNote;
  juce::TextEditor searchBox;
  CatalogueModel catalogueModel;
  ChainModel chainModel;
  juce::ListBox catalogueList;
  juce::ListBox chainList;
  juce::TextButton scanButton { "Atualizar" };
  juce::TextButton addButton { "Adicionar" };
  juce::TextButton removeButton { "Remover" };
  juce::TextButton openButton { "Abrir" };
  juce::TextButton bypassButton { "Bypass" };
  juce::TextButton upButton { cuedeck::u8s(u8"↑") };
  juce::TextButton downButton { cuedeck::u8s(u8"↓") };
  juce::TextButton floatButton { "Destacar" };

  std::vector<int> filteredCatalogue;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FxRackPanel)
};
}

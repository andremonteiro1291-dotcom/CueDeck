#include "ui/views/FxRackPanel.h"
#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"
#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
juce::Font FxRackPanel::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

FxRackPanel::FxRackPanel(cuedeck::plugins::PluginCatalog& catalogIn)
  : catalog(catalogIn),
    catalogueModel(*this),
    chainModel(*this)
{
  using namespace tokens;

  titleLabel.setText(cuedeck::u8s(u8"Configuração VST3 — inserts deste master"), juce::dontSendNotification);
  titleLabel.setFont(segoe(13.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  addAndMakeVisible(titleLabel);

  busLabel.setText(cuedeck::u8s(u8"Seleccione um master no Mixer (botão FX)."), juce::dontSendNotification);
  busLabel.setFont(segoe(12.0f));
  busLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(busLabel);

  warningLabel.setText(cuedeck::u8s(u8"Único sítio para inserts: IComponent / IAudioProcessor / edit controller. ")
                       + cuedeck::u8s(u8"Sample rate, dispositivos e patch: Configurações → Áudio. ")
                       + cuedeck::u8s(u8"Bus principal estéreo (2 canais); aux/sidechain desactivados. Host em processo."),
                       juce::dontSendNotification);
  warningLabel.setFont(segoe(11.0f));
  warningLabel.setColour(juce::Label::textColourId, warning);
  warningLabel.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(warningLabel);

  catalogueHeading.setText(cuedeck::u8s(u8"Módulos VST3 (host)"), juce::dontSendNotification);
  catalogueHeading.setFont(segoe(11.0f, juce::Font::bold));
  catalogueHeading.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(catalogueHeading);

  chainHeading.setText(cuedeck::u8s(u8"Cadeia de inserts (IAudioProcessor)"), juce::dontSendNotification);
  chainHeading.setFont(segoe(11.0f, juce::Font::bold));
  chainHeading.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(chainHeading);

  searchBox.setTextToShowWhenEmpty(cuedeck::u8s(u8"Pesquisar por nome ou fabricante"), textSecondary);
  searchBox.setColour(juce::TextEditor::backgroundColourId, surface);
  searchBox.setColour(juce::TextEditor::textColourId, text);
  searchBox.onTextChange = [this] { filterCatalogue(); };
  addAndMakeVisible(searchBox);

  catalogueList.setModel(&catalogueModel);
  catalogueList.setRowHeight(24);
  catalogueList.setColour(juce::ListBox::backgroundColourId, surface);
  addAndMakeVisible(catalogueList);

  chainList.setModel(&chainModel);
  chainList.setRowHeight(24);
  chainList.setColour(juce::ListBox::backgroundColourId, surface);
  addAndMakeVisible(chainList);

  browserNote.setFont(segoe(11.0f));
  browserNote.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(browserNote);

  auto wire = [this](juce::TextButton& b, auto fn)
  {
    b.onClick = std::move(fn);
    addAndMakeVisible(b);
  };
  wire(scanButton, [this] { rescanCatalogue(); });
  wire(addButton, [this] { addSelectedCatalogueEffect(); });
  wire(removeButton, [this] { removeSelectedChainEffect(); });
  wire(openButton, [this] { openSelectedChainEffect(); });
  wire(bypassButton, [this] { toggleSelectedBypass(); });
  wire(upButton, [this] { moveSelectedChain(-1); });
  wire(downButton, [this] { moveSelectedChain(1); });
  wire(floatButton, [this]
  {
    if (onToggleFloat)
      onToggleFloat();
  });

  filterCatalogue();
  browserNote.setText(catalog.lastStatus(), juce::dontSendNotification);
}

void FxRackPanel::setBus(const cuedeck::persistence::BusDefinition* bus)
{
  const int previousSelection = selectedChainIndex();
  hasBus = bus != nullptr;
  if (bus != nullptr)
    currentBus = *bus;
  else
    currentBus = {};

  busLabel.setText(hasBus
                     ? (cuedeck::u8s(u8"Master seleccionado: ") + currentBus.name)
                     : cuedeck::u8s(u8"Seleccione um master no Mixer (botão FX)."),
                   juce::dontSendNotification);
  refreshChainList();
  if (juce::isPositiveAndBelow(previousSelection, chainModel.getNumRows()))
    chainList.selectRow(previousSelection);
}

void FxRackPanel::setEffectsLocked(bool locked)
{
  effectsLocked = locked;
  addButton.setEnabled(! locked);
  removeButton.setEnabled(! locked);
  bypassButton.setEnabled(! locked);
  upButton.setEnabled(! locked);
  downButton.setEnabled(! locked);
  searchBox.setEnabled(! locked);
  scanButton.setEnabled(! locked);
  catalogueList.setEnabled(! locked);
  openButton.setEnabled(true);
  titleLabel.setText(locked
                       ? cuedeck::u8s(u8"Configuração VST3 — Espetáculo (só edit controller)")
                       : cuedeck::u8s(u8"Configuração VST3 — inserts deste master"),
                     juce::dontSendNotification);
}

void FxRackPanel::setFloating(bool floating)
{
  floatButton.setButtonText(floating ? cuedeck::u8s(u8"Acoplar") : cuedeck::u8s(u8"Destacar"));
}

void FxRackPanel::paint(juce::Graphics& g)
{
  using namespace tokens;
  g.fillAll(panel);
  g.setColour(border);
  g.drawRect(getLocalBounds(), 1);
}

void FxRackPanel::resized()
{
  auto area = getLocalBounds().reduced(8);
  titleLabel.setBounds(area.removeFromTop(20));
  busLabel.setBounds(area.removeFromTop(18));
  if (area.getHeight() > 140)
    warningLabel.setBounds(area.removeFromTop(juce::jmin(48, area.getHeight())));
  else
    warningLabel.setBounds({});

  auto topRow = area.removeFromTop(28);
  floatButton.setBounds(topRow.removeFromRight(90).reduced(2));
  scanButton.setBounds(topRow.removeFromRight(90).reduced(2));
  addButton.setBounds(topRow.removeFromRight(90).reduced(2));
  searchBox.setBounds(topRow.reduced(2));

  auto bottomRow = area.removeFromBottom(30);
  downButton.setBounds(bottomRow.removeFromRight(36).reduced(2));
  upButton.setBounds(bottomRow.removeFromRight(36).reduced(2));
  bypassButton.setBounds(bottomRow.removeFromRight(80).reduced(2));
  removeButton.setBounds(bottomRow.removeFromRight(90).reduced(2));
  openButton.setBounds(bottomRow.removeFromRight(80).reduced(2));

  browserNote.setBounds(area.removeFromBottom(18));

  const int split = juce::jmax(120, area.getWidth() / 2);
  auto left = area.removeFromLeft(split).reduced(0, 2);
  auto right = area.reduced(4, 2);
  catalogueHeading.setBounds(left.removeFromTop(16));
  chainHeading.setBounds(right.removeFromTop(16));
  catalogueList.setBounds(left);
  chainList.setBounds(right);
}

void FxRackPanel::filterCatalogue()
{
  filteredCatalogue = catalog.filter(searchBox.getText());
  catalogueList.deselectAllRows();
  catalogueList.updateContent();
  catalogueList.repaint();
  browserNote.setText(catalog.lastStatus(), juce::dontSendNotification);
}

void FxRackPanel::refreshChainList()
{
  chainList.updateContent();
  chainList.repaint();
}

void FxRackPanel::rescanCatalogue()
{
  juce::String message;
  catalog.rescan(message);
  filterCatalogue();
  browserNote.setText(message, juce::dontSendNotification);
}

void FxRackPanel::addSelectedCatalogueEffect()
{
  if (effectsLocked || ! hasBus || ! onAddEffect)
    return;
  const int row = catalogueList.getSelectedRow();
  if (! juce::isPositiveAndBelow(row, (int) filteredCatalogue.size()))
    return;
  const auto* desc = catalog.getEffect(filteredCatalogue[(size_t) row]);
  if (desc == nullptr)
    return;
  onAddEffect(currentBus.id, desc->fileOrIdentifier, desc->name);
}

void FxRackPanel::removeSelectedChainEffect()
{
  if (effectsLocked || ! hasBus || ! onRemoveEffect)
    return;
  const int index = selectedChainIndex();
  if (index < 0)
    return;
  onRemoveEffect(currentBus.id, index);
}

void FxRackPanel::openSelectedChainEffect()
{
  using cuedeck::diagnostics::DebugCategory;
  using cuedeck::diagnostics::DebugTrace;

  if (! hasBus)
  {
    DebugTrace::log(DebugCategory::UI,
                    cuedeck::u8s(u8"Abrir editor: nenhum master seleccionado."));
    return;
  }
  if (! onOpenEffect)
  {
    DebugTrace::log(DebugCategory::UI,
                    cuedeck::u8s(u8"Abrir editor: callback interno em falta."));
    return;
  }
  const int index = selectedChainIndex();
  if (index < 0)
  {
    DebugTrace::log(DebugCategory::UI,
                    cuedeck::u8s(u8"Abrir editor: seleccione um efeito na cadeia primeiro."));
    return;
  }
  juce::String pluginName = "#" + juce::String(index + 1);
  if (juce::isPositiveAndBelow(index, (int) currentBus.pluginChain.plugins.size()))
  {
    const auto& effect = currentBus.pluginChain.plugins[(size_t) index];
    pluginName = effect.name.isNotEmpty() ? effect.name
                                          : juce::File(effect.pluginIdentifier).getFileNameWithoutExtension();
  }
  DebugTrace::log(DebugCategory::UI,
                  cuedeck::u8s(u8"Clique em Abrir no efeito «") + pluginName
                    + cuedeck::u8s(u8"» (master ") + currentBus.id + ").");
  onOpenEffect(currentBus.id, index);
}

void FxRackPanel::toggleSelectedBypass()
{
  if (effectsLocked || ! hasBus || ! onBypassEffect)
    return;
  const int index = selectedChainIndex();
  if (! juce::isPositiveAndBelow(index, (int) currentBus.pluginChain.plugins.size()))
    return;
  const bool currentlyEnabled = currentBus.pluginChain.plugins[(size_t) index].enabled;
  onBypassEffect(currentBus.id, index, ! currentlyEnabled);
}

void FxRackPanel::moveSelectedChain(int delta)
{
  if (effectsLocked || ! hasBus || ! onMoveEffect)
    return;
  const int index = selectedChainIndex();
  if (index < 0)
    return;
  onMoveEffect(currentBus.id, index, delta);
}

int FxRackPanel::selectedChainIndex() const
{
  return chainList.getSelectedRow();
}

int FxRackPanel::CatalogueModel::getNumRows()
{
  return (int) owner.filteredCatalogue.size();
}

void FxRackPanel::CatalogueModel::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
  using namespace tokens;
  if (! juce::isPositiveAndBelow(row, (int) owner.filteredCatalogue.size()))
    return;
  if (rowIsSelected)
    g.fillAll(accent.withAlpha(0.3f));
  const auto* desc = owner.catalog.getEffect(owner.filteredCatalogue[(size_t) row]);
  if (desc == nullptr)
    return;
  g.setColour(text);
  g.setFont(segoe(12.0f));
  g.drawText(desc->name + cuedeck::u8s(u8"  —  ") + desc->manufacturerName,
             8, 0, width - 16, height, juce::Justification::centredLeft, true);
}

void FxRackPanel::CatalogueModel::listBoxItemDoubleClicked(int, const juce::MouseEvent&)
{
  owner.addSelectedCatalogueEffect();
}

int FxRackPanel::ChainModel::getNumRows()
{
  return owner.hasBus ? (int) owner.currentBus.pluginChain.plugins.size() : 0;
}

void FxRackPanel::ChainModel::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
  using namespace tokens;
  if (! owner.hasBus || ! juce::isPositiveAndBelow(row, (int) owner.currentBus.pluginChain.plugins.size()))
    return;
  if (rowIsSelected)
    g.fillAll(accent.withAlpha(0.3f));
  const auto& effect = owner.currentBus.pluginChain.plugins[(size_t) row];
  const auto label = effect.name.isNotEmpty()
                       ? effect.name
                       : juce::File(effect.pluginIdentifier).getFileNameWithoutExtension();
  const auto textLine = juce::String(row + 1) + ". " + label
                        + (effect.enabled ? juce::String() : cuedeck::u8s(u8"  [bypass]"));
  g.setColour(effect.enabled ? text : textSecondary);
  g.setFont(segoe(12.0f));
  g.drawText(textLine, 8, 0, width - 16, height, juce::Justification::centredLeft, true);
}

void FxRackPanel::ChainModel::listBoxItemDoubleClicked(int, const juce::MouseEvent&)
{
  owner.openSelectedChainEffect();
}
}

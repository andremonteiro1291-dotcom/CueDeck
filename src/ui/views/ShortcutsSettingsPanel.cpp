#include "ui/views/ShortcutsSettingsPanel.h"
#include "app/Utf8.h"
#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
namespace
{
using namespace tokens;
}

class ShortcutsSettingsPanel::CaptureOverlay final : public juce::Component
{
public:
  std::function<void(const juce::KeyPress&)> onCaptured;
  std::function<void()> onCancel;

  void paint(juce::Graphics& g) override
  {
    g.fillAll(juce::Colours::black.withAlpha(0.55f));
    g.setColour(text);
    g.setFont(14.0f);
    g.drawFittedText(cuedeck::u8s(u8"Prima a nova combina\u00e7\u00e3o (Esc cancela)"),
                     getLocalBounds().reduced(16),
                     juce::Justification::centred, 2);
  }

  bool keyPressed(const juce::KeyPress& key) override
  {
    if (key == juce::KeyPress::escapeKey)
    {
      if (onCancel) onCancel();
      return true;
    }
    if (onCaptured) onCaptured(key);
    return true;
  }
};

ShortcutsSettingsPanel::ShortcutsSettingsPanel()
{
  searchEditor.setTextToShowWhenEmpty(cuedeck::u8s(u8"Pesquisar por nome ou tecla\u2026"), textSecondary);
  searchEditor.onTextChange = [this] { rebuildFilter(); };
  addAndMakeVisible(searchEditor);

  list.setRowHeight(28);
  list.setColour(juce::ListBox::backgroundColourId, surface);
  addAndMakeVisible(list);

  hintLabel.setColour(juce::Label::textColourId, textSecondary);
  hintLabel.setFont(12.0f);
  hintLabel.setText(cuedeck::u8s(u8"Os atalhos s\u00e3o por m\u00e1quina \u2014 n\u00e3o mudam ao abrir outro espect\u00e1culo."),
                    juce::dontSendNotification);
  addAndMakeVisible(hintLabel);

  auto style = [](juce::TextButton& b)
  {
    b.setColour(juce::TextButton::buttonColourId, surface);
    b.setColour(juce::TextButton::textColourOffId, text);
  };
  for (auto* b : { &captureButton, &clearButton, &resetRowButton, &applyButton, &cancelButton,
                   &resetAllButton, &exportButton, &importButton })
  {
    style(*b);
    addAndMakeVisible(b);
  }

  captureButton.onClick = [this] { captureSelected(); };
  clearButton.onClick = [this] { clearSelected(); };
  resetRowButton.onClick = [this] { resetSelected(); };
  applyButton.onClick = [this] { applyDraft(); };
  cancelButton.onClick = [this] { cancelDraft(); };
  resetAllButton.onClick = [this] { resetAll(); };
  exportButton.onClick = [this] { doExport(); };
  importButton.onClick = [this] { doImport(); };

  rebuildFilter();
}

ShortcutsSettingsPanel::~ShortcutsSettingsPanel() = default;

void ShortcutsSettingsPanel::setStore(cuedeck::control::KeyBindingStore* store)
{
  store_ = store;
  reload();
}

void ShortcutsSettingsPanel::reload()
{
  draft_ = {};
  if (store_ != nullptr)
  {
    juce::String err;
    draft_.fromVar(store_->toVar(), err);
  }
  draftDirty_ = false;
  rebuildFilter();
}

void ShortcutsSettingsPanel::paint(juce::Graphics& g)
{
  g.fillAll(background);
}

void ShortcutsSettingsPanel::resized()
{
  auto area = getLocalBounds().reduced(8);
  auto top = area.removeFromTop(28);
  searchEditor.setBounds(top);
  area.removeFromTop(6);
  hintLabel.setBounds(area.removeFromTop(20));
  area.removeFromTop(4);

  auto bottom = area.removeFromBottom(64);
  auto row1 = bottom.removeFromTop(28);
  captureButton.setBounds(row1.removeFromLeft(90));
  row1.removeFromLeft(4);
  clearButton.setBounds(row1.removeFromLeft(80));
  row1.removeFromLeft(4);
  resetRowButton.setBounds(row1.removeFromLeft(70));
  row1.removeFromLeft(8);
  applyButton.setBounds(row1.removeFromLeft(80));
  row1.removeFromLeft(4);
  cancelButton.setBounds(row1.removeFromLeft(90));

  bottom.removeFromTop(4);
  auto row2 = bottom.removeFromTop(28);
  resetAllButton.setBounds(row2.removeFromLeft(100));
  row2.removeFromLeft(4);
  exportButton.setBounds(row2.removeFromLeft(110));
  row2.removeFromLeft(4);
  importButton.setBounds(row2.removeFromLeft(110));

  list.setBounds(area);
}

void ShortcutsSettingsPanel::rebuildFilter()
{
  visibleIds.clear();
  const auto q = searchEditor.getText().trim().toLowerCase();
  for (const auto& def : cuedeck::control::ActionCatalog::all())
  {
    const auto keyText = cuedeck::control::ActionCatalog::formatKey(draft_.getBinding(def.id)).toLowerCase();
    if (q.isNotEmpty()
        && ! def.namePt.toLowerCase().contains(q)
        && ! def.id.toLowerCase().contains(q)
        && ! keyText.contains(q)
        && ! cuedeck::control::ActionCatalog::categoryLabel(def.category).toLowerCase().contains(q))
      continue;
    visibleIds.push_back(def.id);
  }
  list.updateContent();
  list.repaint();
}

int ShortcutsSettingsPanel::getNumRows()
{
  return (int) visibleIds.size();
}

void ShortcutsSettingsPanel::paintListBoxItem(int row, juce::Graphics& g, int width, int height, bool selected)
{
  if (! juce::isPositiveAndBelow(row, (int) visibleIds.size()))
    return;

  if (selected)
    g.fillAll(accent.withAlpha(0.25f));

  const auto* def = cuedeck::control::ActionCatalog::find(visibleIds[(size_t) row]);
  if (def == nullptr)
    return;

  const auto keyText = cuedeck::control::ActionCatalog::formatKey(draft_.getBinding(def->id));
  g.setColour(text);
  g.setFont(13.0f);
  auto left = juce::Rectangle<int>(8, 0, width / 2 - 12, height);
  g.drawText(def->namePt, left, juce::Justification::centredLeft, true);

  g.setColour(textSecondary);
  g.setFont(12.0f);
  auto mid = juce::Rectangle<int>(width / 2, 0, width / 4, height);
  g.drawText(cuedeck::control::ActionCatalog::categoryLabel(def->category),
             mid, juce::Justification::centredLeft, true);

  g.setColour(text);
  g.setFont(13.0f);
  auto right = juce::Rectangle<int>(width * 3 / 4, 0, width / 4 - 8, height);
  g.drawText(keyText.isNotEmpty() ? keyText : cuedeck::u8s(u8"(nenhum)"),
             right, juce::Justification::centredRight, true);
}

void ShortcutsSettingsPanel::listBoxItemClicked(int, const juce::MouseEvent&) {}

void ShortcutsSettingsPanel::selectedRowsChanged(int) {}

void ShortcutsSettingsPanel::captureSelected()
{
  const int row = list.getSelectedRow();
  if (! juce::isPositiveAndBelow(row, (int) visibleIds.size()))
    return;

  capturingRow_ = row;
  captureOverlay_ = std::make_unique<CaptureOverlay>();
  addAndMakeVisible(*captureOverlay_);
  captureOverlay_->setBounds(getLocalBounds());
  captureOverlay_->grabKeyboardFocus();
  captureOverlay_->onCancel = [this]
  {
    captureOverlay_.reset();
    capturingRow_ = -1;
  };
  captureOverlay_->onCaptured = [this](const juce::KeyPress& key)
  {
    if (! juce::isPositiveAndBelow(capturingRow_, (int) visibleIds.size()))
    {
      captureOverlay_.reset();
      return;
    }
    const auto id = visibleIds[(size_t) capturingRow_];
    cuedeck::control::KeyBindingCollision collision;
    if (! draft_.setBinding(id, key, false, &collision))
    {
      const auto msg = cuedeck::u8s(u8"Colis\u00e3o com \u00ab")
                       + collision.existingActionName
                       + cuedeck::u8s(u8"\u00bb. Substituir?");
      juce::AlertWindow::showOkCancelBox(
        juce::AlertWindow::QuestionIcon,
        cuedeck::u8s(u8"Atalho em conflito"),
        msg,
        cuedeck::u8s(u8"Substituir"),
        cuedeck::u8s(u8"Cancelar"),
        this,
        juce::ModalCallbackFunction::create([this, id, key](int result)
        {
          if (result != 0)
          {
            draft_.setBinding(id, key, true, nullptr);
            draftDirty_ = true;
            rebuildFilter();
          }
          captureOverlay_.reset();
          capturingRow_ = -1;
        }));
      return;
    }
    draftDirty_ = true;
    rebuildFilter();
    captureOverlay_.reset();
    capturingRow_ = -1;
  };
}

void ShortcutsSettingsPanel::clearSelected()
{
  const int row = list.getSelectedRow();
  if (! juce::isPositiveAndBelow(row, (int) visibleIds.size()))
    return;
  draft_.clearBinding(visibleIds[(size_t) row]);
  draftDirty_ = true;
  rebuildFilter();
}

void ShortcutsSettingsPanel::resetSelected()
{
  const int row = list.getSelectedRow();
  if (! juce::isPositiveAndBelow(row, (int) visibleIds.size()))
    return;
  const auto id = visibleIds[(size_t) row];
  if (const auto* def = cuedeck::control::ActionCatalog::find(id))
  {
    draft_.setBinding(id, def->defaultKey, true, nullptr);
    draftDirty_ = true;
    rebuildFilter();
  }
}

void ShortcutsSettingsPanel::resetAll()
{
  draft_.resetToDefaults();
  draftDirty_ = true;
  rebuildFilter();
}

void ShortcutsSettingsPanel::applyDraft()
{
  if (store_ == nullptr)
    return;
  juce::String err;
  if (! store_->fromVar(draft_.toVar(), err))
    return;
  store_->save();
  draftDirty_ = false;
  if (onBindingsChanged)
    onBindingsChanged();
}

void ShortcutsSettingsPanel::cancelDraft()
{
  reload();
}

void ShortcutsSettingsPanel::doExport()
{
  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Exportar atalhos"),
    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
      .getChildFile("cuedeck-atalhos.json"),
    "*.json");
  chooser->launchAsync(juce::FileBrowserComponent::saveMode
                         | juce::FileBrowserComponent::canSelectFiles
                         | juce::FileBrowserComponent::warnAboutOverwriting,
                       [this, chooser](const juce::FileChooser& fc)
                       {
                         const auto file = fc.getResult();
                         if (file == juce::File())
                           return;
                         juce::String err;
                         if (! draft_.exportJson(file, err) && err.isNotEmpty())
                           juce::AlertWindow::showMessageBoxAsync(
                             juce::AlertWindow::WarningIcon,
                             cuedeck::u8s(u8"Exporta\u00e7\u00e3o"), err);
                       });
}

void ShortcutsSettingsPanel::doImport()
{
  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Importar atalhos"),
    juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
    "*.json");
  chooser->launchAsync(juce::FileBrowserComponent::openMode
                         | juce::FileBrowserComponent::canSelectFiles,
                       [this, chooser](const juce::FileChooser& fc)
                       {
                         const auto file = fc.getResult();
                         if (file == juce::File())
                           return;
                         juce::String err;
                         cuedeck::control::KeyBindingStore temp;
                         if (! temp.importJson(file, err))
                         {
                           juce::AlertWindow::showMessageBoxAsync(
                             juce::AlertWindow::WarningIcon,
                             cuedeck::u8s(u8"Importa\u00e7\u00e3o"),
                             err.isNotEmpty()
                               ? err
                               : cuedeck::u8s(u8"JSON inv\u00e1lido \u2014 perfil actual preservado."));
                           return;
                         }
                         juce::String applyErr;
                         draft_.fromVar(temp.toVar(), applyErr);
                         draftDirty_ = true;
                         rebuildFilter();
                       });
}
}

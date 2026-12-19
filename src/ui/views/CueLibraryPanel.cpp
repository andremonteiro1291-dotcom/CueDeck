#include "ui/views/CueLibraryPanel.h"
#include "app/Localization.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"
#include "ui/TimeFormat.h"

#include <cmath>

namespace cuedeck::ui
{
namespace
{
enum LibraryMenuId
{
  kImport = 1,
  kImportFolder,
  kRename,
  kDuplicate,
  kDelete,
  kReveal,
  kNewCue,
  kAssign,
  kAssignPad,
  kCopyPath,
  kReplace,
  kProperties
};
}

void CueLibraryPanel::styleToolButton(juce::TextButton& button)
{
  using namespace tokens;
  button.setColour(juce::TextButton::buttonColourId, surface);
  button.setColour(juce::TextButton::textColourOffId, text);
  button.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
  addAndMakeVisible(button);
}

CueLibraryPanel::CueLibraryPanel()
{
  using namespace tokens;

  titleLabel.setFont(juce::FontOptions(15.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  titleLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(titleLabel);

  searchBox.setMultiLine(false);
  searchBox.setReturnKeyStartsNewLine(false);
  searchBox.setScrollbarsShown(false);
  searchBox.setCaretVisible(true);
  searchBox.setPopupMenuEnabled(true);
  searchBox.setSelectAllWhenFocused(true);
  searchBox.setFont(juce::Font(juce::FontOptions(13.0f)));
  searchBox.setIndents(8, 4);
  searchBox.setColour(juce::TextEditor::backgroundColourId, surface);
  searchBox.setColour(juce::TextEditor::textColourId, text);
  searchBox.setColour(juce::TextEditor::highlightColourId, accent.withAlpha(0.35f));
  searchBox.setColour(juce::TextEditor::highlightedTextColourId, text);
  searchBox.setColour(juce::TextEditor::outlineColourId, border);
  searchBox.setColour(juce::TextEditor::focusedOutlineColourId, accent);
  searchBox.setColour(juce::CaretComponent::caretColourId, text);
  searchBox.onTextChange = [this] { applyFilter(); };
  addAndMakeVisible(searchBox);

  propsLabel.setFont(juce::FontOptions(11.0f));
  propsLabel.setColour(juce::Label::textColourId, textSecondary);
  propsLabel.setJustificationType(juce::Justification::centredLeft);
  propsLabel.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(propsLabel);

  list.setColour(juce::ListBox::backgroundColourId, panel);
  list.setColour(juce::ListBox::outlineColourId, border);
  list.setRowHeight(48);
  list.setOutlineThickness(0);
  list.setMultipleSelectionEnabled(true);
  list.setClickingTogglesRowSelection(false);
  list.getVerticalScrollBar().setColour(juce::ScrollBar::backgroundColourId, panel);
  list.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, textSecondary);
  addAndMakeVisible(list);

  importButton.onClick = [this] { if (onImport) onImport(); };
  importFolderButton.onClick = [this] { if (onImportFolder) onImportFolder(); };
  renameButton.onClick = [this]
  {
    if (onRenameMedia && selectedPath.isNotEmpty())
      onRenameMedia(selectedPath);
  };
  duplicateButton.onClick = [this]
  {
    const auto paths = selectedPaths();
    if (onDuplicateMedia && ! paths.isEmpty())
      onDuplicateMedia(paths);
  };
  deleteButton.onClick = [this]
  {
    const auto paths = selectedPaths();
    if (onDeleteMedia && ! paths.isEmpty())
      onDeleteMedia(paths);
  };
  revealButton.onClick = [this]
  {
    if (onRevealMedia && selectedPath.isNotEmpty())
      onRevealMedia(selectedPath);
  };
  moreButton.onClick = [this] { showMoreMenu(); };

  for (auto* b : { &importButton, &importFolderButton, &renameButton, &duplicateButton,
                   &deleteButton, &revealButton, &moreButton })
    styleToolButton(*b);

  assignButton.setColour(juce::TextButton::buttonColourId, accent);
  assignButton.setColour(juce::TextButton::buttonOnColourId, accent);
  assignButton.setColour(juce::TextButton::textColourOffId, background);
  assignButton.setColour(juce::TextButton::textColourOnId, background);
  assignButton.onClick = [this]
  {
    if (onAssign && selectedPath.isNotEmpty())
      onAssign(selectedPath);
  };
  assignButton.setEnabled(false);
  addAndMakeVisible(assignButton);

  createButton.onClick = [this]
  {
    if (onCreateCue && selectedPath.isNotEmpty())
      onCreateCue(selectedPath);
  };
  createButton.setColour(juce::TextButton::buttonColourId, surface);
  createButton.setColour(juce::TextButton::textColourOffId, text);
  addAndMakeVisible(createButton);

  emptyLabel.setJustificationType(juce::Justification::centred);
  emptyLabel.setColour(juce::Label::textColourId, textSecondary);
  emptyLabel.setFont(juce::FontOptions(13.0f));
  emptyLabel.setInterceptsMouseClicks(false, false);
  emptyLabel.setVisible(false);
  addAndMakeVisible(emptyLabel);
  retranslate();
}

void CueLibraryPanel::retranslate()
{
  using namespace tokens;
  setName(cuedeck::tr("library.title", u8"Biblioteca"));
  titleLabel.setText(showLocked
                       ? cuedeck::tr("library.locked", u8"Biblioteca (Espetáculo — só leitura)")
                       : cuedeck::tr("library.title", u8"Biblioteca"),
                     juce::dontSendNotification);
  searchBox.setTextToShowWhenEmpty(cuedeck::tr("library.search", u8"Pesquisar ficheiro"), textSecondary);
  searchBox.setTooltip(cuedeck::tr(
      "library.search.tip",
      u8"Filtra a biblioteca por nome de ficheiro ou display. Não altera o projecto."));
  assignButton.setButtonText(cuedeck::tr("library.assign", u8"Atribuir à cue"));
  createButton.setButtonText(cuedeck::tr("library.new_audio_cue", u8"Nova cue Áudio"));
  importButton.setButtonText(cuedeck::tr("library.import", u8"Importar…"));
  importFolderButton.setButtonText(cuedeck::tr("library.import_folder", u8"Pasta…"));
  renameButton.setButtonText(cuedeck::tr("library.rename", u8"Renomear"));
  duplicateButton.setButtonText(cuedeck::tr("library.duplicate", u8"Duplicar"));
  deleteButton.setButtonText(cuedeck::tr("library.delete", u8"Apagar"));
  revealButton.setButtonText(cuedeck::tr("library.reveal", u8"Revelar"));
  moreButton.setButtonText(cuedeck::tr("library.more", u8"⋯"));
  importButton.setTooltip(cuedeck::tr("library.import.tip", u8"Importar ficheiro(s) de áudio"));
  importFolderButton.setTooltip(cuedeck::tr("library.import_folder.tip",
                                            u8"Importar todos os áudios de uma pasta (recursivo)"));
  renameButton.setTooltip(cuedeck::tr("library.rename.tip", u8"Renomear o ficheiro seleccionado"));
  duplicateButton.setTooltip(cuedeck::tr("library.duplicate.tip",
                                         u8"Duplicar na biblioteca (selecção múltipla)"));
  deleteButton.setTooltip(cuedeck::tr("library.delete.tip",
                                      u8"Apagar da biblioteca (selecção múltipla)"));
  revealButton.setTooltip(cuedeck::tr("library.reveal.tip", u8"Abrir no Explorador"));
  moreButton.setTooltip(cuedeck::tr("library.more.tip",
                                    u8"Mais: nova cue, atribuir, copiar caminho, substituir, propriedades"));
  updateEmptyState();
  updatePropertiesStrip();
  updateActionEnabled();
}

CueLibraryPanel::~CueLibraryPanel()
{
  searchBox.onTextChange = nullptr;
  assignButton.onClick = nullptr;
  createButton.onClick = nullptr;
  importButton.onClick = nullptr;
  importFolderButton.onClick = nullptr;
  renameButton.onClick = nullptr;
  duplicateButton.onClick = nullptr;
  deleteButton.onClick = nullptr;
  revealButton.onClick = nullptr;
  moreButton.onClick = nullptr;
  list.setModel(nullptr);
}

void CueLibraryPanel::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
  g.setColour(tokens::border);
  g.fillRect(getWidth() - 1, 0, 1, getHeight());
}

void CueLibraryPanel::resized()
{
  auto area = getLocalBounds().reduced(12, 10);
  titleLabel.setBounds(area.removeFromTop(24));
  area.removeFromTop(6);

  auto row1 = area.removeFromTop(28);
  const int gap = 4;
  const int n1 = 3;
  const int w1 = juce::jmax(40, (row1.getWidth() - gap * (n1 - 1)) / n1);
  importButton.setBounds(row1.removeFromLeft(w1));
  row1.removeFromLeft(gap);
  importFolderButton.setBounds(row1.removeFromLeft(w1));
  row1.removeFromLeft(gap);
  moreButton.setBounds(row1);

  area.removeFromTop(4);
  auto row2 = area.removeFromTop(28);
  const int n2 = 4;
  const int w2 = juce::jmax(36, (row2.getWidth() - gap * (n2 - 1)) / n2);
  renameButton.setBounds(row2.removeFromLeft(w2));
  row2.removeFromLeft(gap);
  duplicateButton.setBounds(row2.removeFromLeft(w2));
  row2.removeFromLeft(gap);
  deleteButton.setBounds(row2.removeFromLeft(w2));
  row2.removeFromLeft(gap);
  revealButton.setBounds(row2);

  area.removeFromTop(6);
  searchBox.setBounds(area.removeFromTop(30));
  area.removeFromTop(4);
  propsLabel.setBounds(area.removeFromTop(34));
  area.removeFromTop(6);

  createButton.setBounds(area.removeFromBottom(34));
  area.removeFromBottom(6);
  assignButton.setBounds(area.removeFromBottom(34));
  area.removeFromBottom(8);
  list.setBounds(area);
  emptyLabel.setBounds(area.reduced(8, 24));
}

void CueLibraryPanel::setEntries(const std::vector<cuedeck::media::MediaEntry>& next)
{
  if (next.size() == entries.size())
  {
    bool same = true;
    for (size_t i = 0; i < next.size(); ++i)
    {
      const auto& current = entries[i];
      const auto& incoming = next[i];
      if (current.relativePath != incoming.relativePath
          || current.displayName != incoming.displayName
          || current.channels != incoming.channels
          || std::abs(current.sampleRate - incoming.sampleRate) > 0.01
          || std::abs(current.durationSec - incoming.durationSec) > 0.001)
      {
        same = false;
        break;
      }
    }
    if (same)
      return;
  }

  entries = next;
  applyFilter();
}

int CueLibraryPanel::getNumRows()
{
  return (int) visible.size();
}

void CueLibraryPanel::paintListBoxItem(int rowNumber,
                                       juce::Graphics& g,
                                       int width,
                                       int height,
                                       bool rowIsSelected)
{
  if (! juce::isPositiveAndBelow(rowNumber, (int) visible.size()))
    return;

  const auto& entry = visible[(size_t) rowNumber];
  auto bounds = juce::Rectangle<float>(0.0f, 1.0f, (float) width, (float) height - 2.0f);
  g.setColour(rowIsSelected ? tokens::accent : tokens::surface);
  g.fillRoundedRectangle(bounds.reduced(2.0f), 6.0f);

  const auto primary = rowIsSelected ? tokens::background : tokens::text;
  const auto secondary = rowIsSelected ? tokens::background.withAlpha(0.78f) : tokens::textSecondary;

  const int pad = 10;
  const int durationWidth = 72;
  const int textWidth = juce::jmax(24, width - pad * 2 - durationWidth - 6);
  const auto fileName = juce::File(entry.relativePath).getFileName();
  const auto title = entry.displayName.isNotEmpty() ? entry.displayName : fileName;

  g.setColour(primary);
  g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  g.drawText(title, pad, 4, textWidth, height / 2 - 2, juce::Justification::centredLeft, true);

  g.setColour(secondary);
  g.setFont(juce::FontOptions(11.0f));
  g.drawText(entry.relativePath, pad, height / 2 - 2, textWidth, height / 2 - 2,
             juce::Justification::centredLeft, true);

  g.setFont(juce::FontOptions(12.0f));
  g.drawText(formatDuration(entry.durationSec),
             width - pad - durationWidth, 0, durationWidth, height,
             juce::Justification::centredRight, true);
}

void CueLibraryPanel::listBoxItemClicked(int row, const juce::MouseEvent& event)
{
  if (event.mods.isPopupMenu())
    showRowContextMenu(row, event.getScreenPosition());
}

void CueLibraryPanel::populateActionMenu(juce::PopupMenu& menu, bool forToolbarMore) const
{
  const bool hasSel = selectedPath.isNotEmpty();
  const bool canEdit = ! showLocked;
  if (! forToolbarMore)
  {
    menu.addItem(kImport, cuedeck::tr("library.import", u8"Importar…"), canEdit);
    menu.addItem(kImportFolder, cuedeck::tr("library.import_folder_full", u8"Importar pasta…"), canEdit);
    menu.addSeparator();
    menu.addItem(kRename, cuedeck::tr("library.rename", u8"Renomear"), canEdit && hasSel);
    menu.addItem(kDuplicate, cuedeck::tr("library.duplicate", u8"Duplicar na biblioteca"),
                 canEdit && hasSel);
    menu.addItem(kDelete, cuedeck::tr("library.delete_full", u8"Apagar da biblioteca…"),
                 canEdit && hasSel);
    menu.addSeparator();
    menu.addItem(kReveal, cuedeck::tr("library.reveal_full", u8"Revelar no Explorador"), hasSel);
  }

  menu.addItem(kNewCue, cuedeck::tr("library.new_audio_cue", u8"Nova cue Áudio"), canEdit && hasSel);
  menu.addItem(kAssign, cuedeck::tr("library.assign", u8"Atribuir à cue"),
               canEdit && hasSel && onAssign != nullptr);
  menu.addItem(kAssignPad, cuedeck::tr("library.assign_pad", u8"Atribuir ao pad seleccionado"),
               canEdit && hasSel && onAssignToPad != nullptr);
  menu.addSeparator();
  menu.addItem(kCopyPath, cuedeck::tr("library.copy_path", u8"Copiar caminho"), hasSel);
  menu.addItem(kReplace, cuedeck::tr("library.replace", u8"Substituir ficheiro…"), canEdit && hasSel);
  menu.addItem(kProperties, cuedeck::tr("library.properties", u8"Propriedades…"), hasSel);
}

void CueLibraryPanel::handleMenuResult(int result)
{
  const auto paths = selectedPaths();
  switch (result)
  {
    case kImport:
      if (onImport) onImport();
      break;
    case kImportFolder:
      if (onImportFolder) onImportFolder();
      break;
    case kRename:
      if (onRenameMedia && selectedPath.isNotEmpty()) onRenameMedia(selectedPath);
      break;
    case kDuplicate:
      if (onDuplicateMedia && ! paths.isEmpty()) onDuplicateMedia(paths);
      break;
    case kDelete:
      if (onDeleteMedia && ! paths.isEmpty()) onDeleteMedia(paths);
      break;
    case kReveal:
      if (onRevealMedia && selectedPath.isNotEmpty()) onRevealMedia(selectedPath);
      break;
    case kNewCue:
      if (onCreateCue && selectedPath.isNotEmpty()) onCreateCue(selectedPath);
      break;
    case kAssign:
      if (onAssign && selectedPath.isNotEmpty()) onAssign(selectedPath);
      break;
    case kAssignPad:
      if (onAssignToPad && selectedPath.isNotEmpty()) onAssignToPad(selectedPath);
      break;
    case kCopyPath:
      if (onCopyPath && selectedPath.isNotEmpty()) onCopyPath(selectedPath);
      break;
    case kReplace:
      if (onReplaceMedia && selectedPath.isNotEmpty()) onReplaceMedia(selectedPath);
      break;
    case kProperties:
      if (onShowProperties && selectedPath.isNotEmpty()) onShowProperties(selectedPath);
      break;
    default:
      break;
  }
}

void CueLibraryPanel::showRowContextMenu(int row, juce::Point<int> screenPosition)
{
  if (! juce::isPositiveAndBelow(row, (int) visible.size()))
    return;

  if (! list.isRowSelected(row))
  {
    selectedPath = visible[(size_t) row].relativePath;
    list.selectRow(row);
  }
  else if (selectedPath.isEmpty())
    selectedPath = visible[(size_t) row].relativePath;

  updateActionEnabled();

  juce::PopupMenu menu;
  populateActionMenu(menu, false);
  menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(
                       { screenPosition.x, screenPosition.y, 1, 1 }),
                     [safe = juce::Component::SafePointer<CueLibraryPanel>(this)](int result)
                     {
                       if (safe != nullptr && result != 0)
                         safe->handleMenuResult(result);
                     });
}

void CueLibraryPanel::showMoreMenu()
{
  juce::PopupMenu menu;
  populateActionMenu(menu, true);
  menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&moreButton),
                     [safe = juce::Component::SafePointer<CueLibraryPanel>(this)](int result)
                     {
                       if (safe != nullptr && result != 0)
                         safe->handleMenuResult(result);
                     });
}

void CueLibraryPanel::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
  if (showLocked || ! juce::isPositiveAndBelow(row, (int) visible.size()))
    return;
  selectedPath = visible[(size_t) row].relativePath;
  updateActionEnabled();
  if (onCreateCue && selectedPath.isNotEmpty())
    onCreateCue(selectedPath);
}

juce::var CueLibraryPanel::getDragSourceDescription(const juce::SparseSet<int>& rowsToDescribe)
{
  if (showLocked || rowsToDescribe.size() == 0)
    return {};
  const int row = rowsToDescribe[0];
  if (! juce::isPositiveAndBelow(row, (int) visible.size()))
    return {};
  return juce::var("cuedeck-media:" + visible[(size_t) row].relativePath);
}

void CueLibraryPanel::selectedRowsChanged(int lastRowSelected)
{
  if (suppressSelection)
    return;

  if (juce::isPositiveAndBelow(lastRowSelected, (int) visible.size()))
    selectedPath = visible[(size_t) lastRowSelected].relativePath;
  else
  {
    const auto paths = selectedPaths();
    selectedPath = paths.isEmpty() ? juce::String() : paths[0];
  }

  updateActionEnabled();
  updatePropertiesStrip();
}

juce::StringArray CueLibraryPanel::selectedPaths() const
{
  juce::StringArray paths;
  const auto rows = list.getSelectedRows();
  for (int i = 0; i < rows.size(); ++i)
  {
    const int row = rows[i];
    if (juce::isPositiveAndBelow(row, (int) visible.size()))
      paths.addIfNotAlreadyThere(visible[(size_t) row].relativePath);
  }
  if (paths.isEmpty() && selectedPath.isNotEmpty())
    paths.add(selectedPath);
  return paths;
}

const cuedeck::media::MediaEntry* CueLibraryPanel::findEntry(const juce::String& relativePath) const
{
  for (const auto& e : entries)
    if (e.relativePath == relativePath)
      return &e;
  return nullptr;
}

void CueLibraryPanel::updatePropertiesStrip()
{
  if (selectedPath.isEmpty())
  {
    propsLabel.setText(cuedeck::tr("library.props.none", u8"Nenhum ficheiro seleccionado."),
                       juce::dontSendNotification);
    return;
  }

  const auto* entry = findEntry(selectedPath);
  const auto file = cuedeck::media::MediaLibrary::resolvePath(selectedPath);
  const auto sizeBytes = file.existsAsFile() ? file.getSize() : (juce::int64) 0;
  juce::String sizeText;
  if (sizeBytes >= 1024 * 1024)
    sizeText = juce::String((double) sizeBytes / (1024.0 * 1024.0), 1) + " MB";
  else if (sizeBytes >= 1024)
    sizeText = juce::String((double) sizeBytes / 1024.0, 0) + " KB";
  else
    sizeText = juce::String((int) sizeBytes) + " B";

  const double dur = entry != nullptr ? entry->durationSec : 0.0;
  const int ch = entry != nullptr ? entry->channels : 0;
  const double sr = entry != nullptr ? entry->sampleRate : 0.0;

  propsLabel.setText(formatDuration(dur) + "  ·  "
                       + juce::String(ch) + " ch  ·  "
                       + juce::String((int) std::lround(sr)) + " Hz  ·  "
                       + sizeText + "\n" + selectedPath,
                     juce::dontSendNotification);
}

void CueLibraryPanel::applyFilter()
{
  const auto query = searchBox.getText().trim();
  const auto previousPath = selectedPath;

  visible.clear();
  visible.reserve(entries.size());

  for (const auto& entry : entries)
    if (query.isEmpty() || matchesFileName(entry, query))
      visible.push_back(entry);

  if (previousPath.isNotEmpty())
  {
    selectedPath.clear();
    for (const auto& entry : visible)
    {
      if (entry.relativePath == previousPath)
      {
        selectedPath = previousPath;
        break;
      }
    }
  }

  syncSelection();
}

void CueLibraryPanel::syncSelection()
{
  int rowToSelect = -1;
  if (selectedPath.isNotEmpty())
  {
    for (int i = 0; i < (int) visible.size(); ++i)
    {
      if (visible[(size_t) i].relativePath == selectedPath)
      {
        rowToSelect = i;
        break;
      }
    }
  }

  if (rowToSelect < 0)
    selectedPath.clear();

  suppressSelection = true;
  list.updateContent();

  if (rowToSelect >= 0)
    list.selectRow(rowToSelect);
  else
    list.deselectAllRows();

  suppressSelection = false;
  updateActionEnabled();
  updateEmptyState();
  updatePropertiesStrip();
  list.repaint();
}

void CueLibraryPanel::updateEmptyState()
{
  if (! visible.empty())
  {
    emptyLabel.setVisible(false);
    return;
  }

  emptyLabel.setVisible(true);
  if (entries.empty())
    emptyLabel.setText(cuedeck::tr("library.empty",
                                   u8"Sem ficheiros na biblioteca — use Importar… para adicionar"),
                       juce::dontSendNotification);
  else
    emptyLabel.setText(cuedeck::tr("library.empty_filter",
                                   u8"Nenhum ficheiro corresponde à pesquisa (Esc limpa)"),
                       juce::dontSendNotification);
}

void CueLibraryPanel::setShowLockedHint(bool locked)
{
  showLocked = locked;
  titleLabel.setText(locked
                       ? cuedeck::tr("library.locked", u8"Biblioteca (Espetáculo — só leitura)")
                       : cuedeck::tr("library.title", u8"Biblioteca"),
                     juce::dontSendNotification);
  assignButton.setTooltip(locked
                            ? cuedeck::tr("library.assign.locked",
                                          u8"Bloqueado em Espetáculo — atribuir só em Ensaio")
                            : cuedeck::tr("library.assign.tip",
                                          u8"Atribui o ficheiro seleccionado à cue activa"));
  updateActionEnabled();
}

void CueLibraryPanel::updateActionEnabled()
{
  const bool hasSel = selectedPath.isNotEmpty();
  const bool multi = selectedPaths().size() > 0;
  const bool canEdit = ! showLocked;

  importButton.setEnabled(canEdit);
  importFolderButton.setEnabled(canEdit && onImportFolder != nullptr);
  renameButton.setEnabled(canEdit && hasSel);
  duplicateButton.setEnabled(canEdit && multi);
  deleteButton.setEnabled(canEdit && multi);
  revealButton.setEnabled(hasSel);
  moreButton.setEnabled(true);
  createButton.setEnabled(canEdit && hasSel);
  assignButton.setEnabled(canEdit && hasSel && onAssign != nullptr);
}

bool CueLibraryPanel::matchesFileName(const cuedeck::media::MediaEntry& entry, const juce::String& query)
{
  const auto fileName = juce::File(entry.relativePath).getFileName();
  return fileName.containsIgnoreCase(query)
         || entry.displayName.containsIgnoreCase(query);
}

juce::String CueLibraryPanel::formatDuration(double sec)
{
  return formatDurationClock(sec);
}

bool CueLibraryPanel::isInterestedInFileDrag(const juce::StringArray& files)
{
  return ! showLocked && ! files.isEmpty();
}

void CueLibraryPanel::filesDropped(const juce::StringArray& files, int, int)
{
  if (! showLocked && onImportFiles)
    onImportFiles(files);
}

}

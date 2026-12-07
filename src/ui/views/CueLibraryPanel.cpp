#include "ui/views/CueLibraryPanel.h"
#include "app/Localization.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

#include <cmath>

namespace cuedeck::ui
{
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
  searchBox.setTooltip(cuedeck::u8s(
      u8"Filtra a biblioteca por nome de ficheiro ou display. Não altera o projecto."));
  searchBox.setColour(juce::TextEditor::backgroundColourId, surface);
  searchBox.setColour(juce::TextEditor::textColourId, text);
  searchBox.setColour(juce::TextEditor::highlightColourId, accent.withAlpha(0.35f));
  searchBox.setColour(juce::TextEditor::highlightedTextColourId, text);
  searchBox.setColour(juce::TextEditor::outlineColourId, border);
  searchBox.setColour(juce::TextEditor::focusedOutlineColourId, accent);
  searchBox.setColour(juce::CaretComponent::caretColourId, text);
  searchBox.onTextChange = [this] { applyFilter(); };
  addAndMakeVisible(searchBox);

  list.setColour(juce::ListBox::backgroundColourId, panel);
  list.setColour(juce::ListBox::outlineColourId, border);
  list.setRowHeight(48);
  list.setOutlineThickness(0);
  list.setMultipleSelectionEnabled(false);
  list.setClickingTogglesRowSelection(false);
  list.getVerticalScrollBar().setColour(juce::ScrollBar::backgroundColourId, panel);
  list.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, textSecondary);
  addAndMakeVisible(list);

  assignButton.setColour(juce::TextButton::buttonColourId, accent);
  assignButton.setColour(juce::TextButton::buttonOnColourId, accent);
  assignButton.setColour(juce::TextButton::textColourOffId, background);
  assignButton.setColour(juce::TextButton::textColourOnId, background);
  assignButton.onClick = [this]
  {
    if (! onAssign || selectedPath.isEmpty())
      return;

    const juce::String path = selectedPath;
    onAssign(path);
  };
  assignButton.setEnabled(false);
  addAndMakeVisible(assignButton);

  importButton.onClick = [this] { if (onImport) onImport(); };
  createButton.onClick = [this] { if (onCreateCue && selectedPath.isNotEmpty()) onCreateCue(selectedPath); };
  for (auto* button : { &importButton, &createButton })
  {
    button->setColour(juce::TextButton::buttonColourId, surface);
    button->setColour(juce::TextButton::textColourOffId, text);
    addAndMakeVisible(*button);
  }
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
  assignButton.setButtonText(cuedeck::tr("library.assign", u8"Atribuir à cue"));
  importButton.setButtonText(cuedeck::tr("library.import", u8"Importar áudio…"));
  createButton.setButtonText(cuedeck::tr("library.new_audio_cue", u8"Nova cue Áudio"));
  updateEmptyState();
}

CueLibraryPanel::~CueLibraryPanel()
{
  searchBox.onTextChange = nullptr;
  assignButton.onClick = nullptr;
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
  area.removeFromTop(8);
  importButton.setBounds(area.removeFromTop(32));
  area.removeFromTop(6);
  searchBox.setBounds(area.removeFromTop(30));
  area.removeFromTop(8);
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

    // O refresh corre a 15 Hz. Não reconstruir a lista se nada mudou,
    // senão a pesquisa e o scroll saltam.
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

void CueLibraryPanel::listBoxItemClicked(int /*row*/, const juce::MouseEvent&)
{
  // A selecção fica em selectedRowsChanged. O clique não reproduz áudio nem atribui a cue.
}

void CueLibraryPanel::listBoxItemDoubleClicked(int row, const juce::MouseEvent&)
{
  if (showLocked || ! juce::isPositiveAndBelow(row, (int) visible.size()))
    return;
  selectedPath = visible[(size_t) row].relativePath;
  updateAssignEnabled();
  // Duplo clique: criar cue Áudio com este ficheiro (mesmo fluxo que «Nova cue Áudio»).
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
    selectedPath.clear();

  updateAssignEnabled();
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
  updateAssignEnabled();
  updateEmptyState();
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
                                   u8"Sem ficheiros na biblioteca — use Importar áudio… para adicionar"),
                       juce::dontSendNotification);
  else
    emptyLabel.setText(cuedeck::tr("library.empty_filter",
                                   u8"Nenhum ficheiro corresponde à pesquisa (Esc limpa)"),
                       juce::dontSendNotification);
}

void CueLibraryPanel::setShowLockedHint(bool locked)
{
  showLocked = locked;
  importButton.setEnabled(! locked);
  createButton.setEnabled(! locked && selectedPath.isNotEmpty());
  titleLabel.setText(locked
                       ? cuedeck::tr("library.locked", u8"Biblioteca (Espetáculo — só leitura)")
                       : cuedeck::tr("library.title", u8"Biblioteca"),
                     juce::dontSendNotification);
  assignButton.setTooltip(locked
                            ? cuedeck::u8s(u8"Bloqueado em Espetáculo — atribuir só em Ensaio")
                            : cuedeck::u8s(u8"Atribui o ficheiro seleccionado à cue activa"));
  updateAssignEnabled();
}

void CueLibraryPanel::updateAssignEnabled()
{
  createButton.setEnabled(! showLocked && selectedPath.isNotEmpty());
  assignButton.setEnabled(! showLocked && selectedPath.isNotEmpty());
}

bool CueLibraryPanel::matchesFileName(const cuedeck::media::MediaEntry& entry, const juce::String& query)
{
  const auto fileName = juce::File(entry.relativePath).getFileName();
  return fileName.containsIgnoreCase(query)
         || entry.displayName.containsIgnoreCase(query);
}

juce::String CueLibraryPanel::formatDuration(double sec)
{
  if (! std::isfinite(sec) || sec < 0.0)
    sec = 0.0;

  const int totalTenths = (int) std::llround(sec * 10.0);
  const int mins = totalTenths / 600;
  const int secs = (totalTenths / 10) % 60;
  const int tenths = totalTenths % 10;
  return juce::String::formatted("%02d:%02d.%d", mins, secs, tenths);
}
bool CueLibraryPanel::isInterestedInFileDrag(const juce::StringArray& files)
{
  return ! showLocked && ! files.isEmpty();
}

void CueLibraryPanel::filesDropped(const juce::StringArray& files, int, int)
{
  if (! showLocked && onImportFiles) onImportFiles(files);
}

}

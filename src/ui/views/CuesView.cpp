#include "ui/views/CuesView.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

#include "media/MediaImporter.h"
#include "media/MediaLibrary.h"
#include "ui/LookAndFeelTokens.h"

#include <algorithm>
#include <cmath>

namespace cuedeck::ui
{
namespace
{
juce::Colour colourFromHex(const juce::String& hex, juce::Colour fallback)
{
  auto h = hex.trim().unquoted();
  if (h.startsWithIgnoreCase("0x"))
    h = h.substring(2);
  if (h.startsWith("#"))
    h = h.substring(1);
  if (h.length() == 6)
    return juce::Colour((juce::uint32) (0xff000000u | (juce::uint32) h.getHexValue32()));
  return fallback;
}

bool isMarkerCue(const cuedeck::persistence::CueDefinition& cue)
{
  const auto key = cue.type.trim();
  return key.equalsIgnoreCase("Marker")
      || key.equalsIgnoreCase("Note")
      || key.equalsIgnoreCase("Memo");
}

bool omitsEmptyMediaWarning(const cuedeck::persistence::CueDefinition& cue)
{
  const auto key = cue.type.trim();
  return isMarkerCue(cue)
      || key.equalsIgnoreCase("Group")
      || key.equalsIgnoreCase("Playlist")
      || key.equalsIgnoreCase("Wait")
      || key.equalsIgnoreCase("Fade")
      || key.equalsIgnoreCase("Stop")
      || key.equalsIgnoreCase("Pause")
      || key.equalsIgnoreCase("Resume")
      || key.equalsIgnoreCase("Snapshot")
      || key.equalsIgnoreCase("Recall")
      || key.equalsIgnoreCase("SnapshotRecall")
      || key.equalsIgnoreCase("MidiSend")
      || key.equalsIgnoreCase("Timecode")
      || key.equalsIgnoreCase("OscSend");
}

bool isChildListCue(const cuedeck::persistence::CueDefinition& cue)
{
  const auto key = cue.type.trim();
  return key.equalsIgnoreCase("Group") || key.equalsIgnoreCase("Playlist");
}

juce::String groupTitle(const cuedeck::persistence::CueDefinition& cue)
{
  if (! isChildListCue(cue))
    return cue.name;
  return cue.name + " (" + juce::String((int) cue.childCueIds.size()) + ")";
}

juce::String groupMembershipLabel(const cuedeck::persistence::CueDefinition& cue)
{
  if (! isChildListCue(cue) || cue.mediaPath.isNotEmpty())
    return {};
  const int count = (int) cue.childCueIds.size();
  if (count <= 0)
    return cuedeck::u8s(u8"sem membros");
  if (count == 1)
    return cuedeck::u8s(u8"1 membro");
  return juce::String(count) + cuedeck::u8s(u8" membros");
}
}

CuesView::CuesView()
{
  using namespace tokens;

  titleLabel.setText(cuedeck::u8s(u8"Lista de cues"), juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  filterEditor.setTextToShowWhenEmpty(cuedeck::u8s(u8"Pesquisar cues..."), textSecondary);
  filterEditor.setTooltip(cuedeck::u8s(
      u8"Ctrl+F foca o filtro. Enter com nº exato seleciona a cue. Esc limpa. Ctrl+J salta à standby (limpa filtro se estiver escondida)."));
  filterEditor.setColour(juce::TextEditor::backgroundColourId, panel);
  filterEditor.setColour(juce::TextEditor::outlineColourId, border);
  filterEditor.setColour(juce::TextEditor::textColourId, text);
  filterEditor.setColour(juce::TextEditor::focusedOutlineColourId, blue);
  filterEditor.setFont(juce::FontOptions(13.0f));
  filterEditor.onTextChange = [this]
  {
    rebuildVisibleRows();
    list.updateContent();
    suppressCallback = true;
    const int row = rowForCueIndex(selectedIndex);
    if (row >= 0)
      list.selectRow(row, false, false);
    else
      list.deselectAllRows();
    suppressCallback = false;
    list.repaint();
  };
  filterEditor.onReturnKey = [this]
  {
    // Enter com número exacto: selecciona e arma standby (gesto de ensaio rápido).
    const auto want = filterEditor.getText().trim();
    if (want.isEmpty())
      return;
    for (int i = 0; i < (int) cues.size(); ++i)
    {
      if (! cues[(size_t) i].number.trim().equalsIgnoreCase(want))
        continue;
      if (rowForCueIndex(i) < 0)
      {
        filterEditor.clear();
        rebuildVisibleRows();
        list.updateContent();
      }
      const int row = rowForCueIndex(i);
      if (row < 0)
        return;
      suppressCallback = true;
      list.selectRow(row, true, true);
      suppressCallback = false;
      selectedIndex = i;
      if (onCueSelected)
        onCueSelected(i);
      list.scrollToEnsureRowIsOnscreen(row);
      list.grabKeyboardFocus();
      return;
    }
  };
  filterEditor.addKeyListener(this);
  addAndMakeVisible(filterEditor);

  moreButton.setButtonText(cuedeck::u8s(u8"Editar…"));
  prepareButton.setButtonText(cuedeck::u8s(u8"Preparar GO"));
  newButton.setButtonText(cuedeck::u8s(u8"Nova cue"));
  renameButton.setButtonText(cuedeck::u8s(u8"Renomear"));
  duplicateButton.setButtonText(cuedeck::u8s(u8"Duplicar"));
  playButton.setButtonText(cuedeck::u8s(u8"Reproduzir"));
  pauseButton.setButtonText(cuedeck::u8s(u8"Pausar / Retomar"));
  stopButton.setButtonText(cuedeck::u8s(u8"Parar"));
  loopButton.setButtonText(cuedeck::u8s(u8"Repetir"));

  for (auto* button : { &newButton, &moreButton, &prepareButton, &renameButton, &duplicateButton,
                        &playButton, &pauseButton, &stopButton, &loopButton })
  {
    button->setColour(juce::TextButton::buttonColourId, surface);
    button->setColour(juce::TextButton::buttonOnColourId, accent);
    button->setColour(juce::TextButton::textColourOffId, text);
    button->setColour(juce::TextButton::textColourOnId, background);
    button->setWantsKeyboardFocus(false);
    addAndMakeVisible(*button);
  }
  newButton.onClick = [this]
  {
    juce::PopupMenu menu;
    menu.addItem(1, cuedeck::u8s(u8"Áudio"));
    menu.addItem(2, "Espera");
    menu.addItem(3, "Grupo");
    menu.addItem(4, "Playlist");
    menu.addItem(5, "Marcador");
    menu.addItem(6, "Fade");
    menu.addItem(7, "MIDI");
    menu.addItem(8, "Parar tudo");
    menu.addItem(9, "Pausar tudo");
    menu.addItem(10, "Retomar tudo");
    menu.addItem(11, "Snapshot");
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&newButton),
      [safe = juce::Component::SafePointer<CuesView>(this)](int result)
      {
        if (safe == nullptr || safe->liveShowHint) return;
        std::function<void()> action;
        switch (result)
        {
          case 1: action = safe->onInsertBlankCue; break;
          case 2: action = safe->onInsertWaitCue; break;
          case 3: action = safe->onInsertGroupCue; break;
          case 4: action = safe->onInsertPlaylistCue; break;
          case 5: action = safe->onInsertMarkerCue; break;
          case 6: action = safe->onInsertFadeCue; break;
          case 7: action = safe->onInsertMidiSendCue; break;
          case 8: action = safe->onInsertStopCue; break;
          case 9: action = safe->onInsertPauseCue; break;
          case 10: action = safe->onInsertResumeCue; break;
          case 11: action = safe->onInsertSnapshotCue; break;
        }
        if (action) action();
      });
  };
  moreButton.onClick = [this] { showCueMenu(); };
  prepareButton.onClick = [this] { prepareCue(selectedIndex); };
  prepareButton.setTooltip(cuedeck::u8s(u8"Define a cue selecionada como próxima no GO. Não reproduz áudio."));
  playButton.setColour(juce::TextButton::buttonColourId, accent.withAlpha(0.2f));
  playButton.setColour(juce::TextButton::textColourOffId, accent);
  selectionLabel.setFont(juce::FontOptions(12.0f));
  selectionLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(selectionLabel);
  renameButton.onClick = [this] { if (onRenameCue) onRenameCue(selectedIndex); };
  duplicateButton.onClick = [this] { if (onDuplicateCue) onDuplicateCue(selectedIndex); };
  playButton.onClick = [this] { if (onPlayCue) onPlayCue(selectedIndex); };
  pauseButton.onClick = [this] { if (onPauseCue) onPauseCue(selectedIndex); };
  stopButton.onClick = [this] { if (onStopCue) onStopCue(selectedIndex); };
  loopButton.onClick = [this] { if (onToggleLoop) onToggleLoop(selectedIndex); };
  playButton.setTooltip(cuedeck::u8s(u8"Reproduzir a cue selecionada (não prepara standby)"));
  pauseButton.setTooltip(cuedeck::u8s(u8"Pausar a reprodução da cue selecionada"));
  stopButton.setTooltip(cuedeck::u8s(u8"Parar a reprodução da cue selecionada"));
  loopButton.setTooltip(cuedeck::u8s(u8"Ativar ou desativar repetição da região da cue selecionada"));
  list.setColour(juce::ListBox::backgroundColourId, panel);
  list.setColour(juce::ListBox::outlineColourId, border);
  list.setRowHeight(52);
  list.setMultipleSelectionEnabled(false);
  list.setClickingTogglesRowSelection(false);
  list.setOutlineThickness(0);
  list.addKeyListener(this);
  list.setTooltip(cuedeck::u8s(u8"Arraste uma cue para reordenar (bloqueado com filtro ou em Espetáculo)."));
  list.onInterested = [this](const juce::DragAndDropTarget::SourceDetails& details)
  {
    const auto desc = details.description.toString();
    if (isLibraryMediaDrag(desc))
      return ! liveShowHint && onAssignLibraryPath != nullptr;
    return canReorderByDrag() && isCueReorderDrag(desc);
  };
  list.onDragMove = [this](const juce::DragAndDropTarget::SourceDetails& details)
  {
    if (isLibraryMediaDrag(details.description.toString()))
    {
      list.dragInsertRow = -1;
      return;
    }
    handleCueReorderDragMove(details);
  };
  list.onDropped = [this](const juce::DragAndDropTarget::SourceDetails& details)
  {
    if (isLibraryMediaDrag(details.description.toString()))
    {
      handleLibraryMediaDrop(details);
      return;
    }
    handleCueReorderDrop(details);
  };
  list.onDragExit = [this]
  {
    list.dragInsertRow = -1;
  };
  list.onPaintInsertLine = [this](juce::Graphics& g) { paintCueReorderInsertLine(g); };
  addAndMakeVisible(list);
  loadColumnWidths();
}

CuesView::~CuesView()
{
  filterEditor.removeKeyListener(this);
  list.removeKeyListener(this);
}

void CuesView::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);

  auto headerArea = getLocalBounds().reduced(18, 14);
  headerArea.removeFromTop(84);
  lastHeaderBounds = headerArea.removeFromTop(26);
  paintHeader(g, lastHeaderBounds);
  g.setColour(tokens::border.withAlpha(0.5f));
  const int footer = list.getBottom() + 8;
  g.drawHorizontalLine(footer, 18.0f, (float) getWidth() - 18.0f);

  if (cues.empty())
  {
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(cuedeck::u8s(u8"Projecto sem cues — Ctrl+N ou Biblioteca para começar."),
               list.getBounds().reduced(16, 24),
               juce::Justification::centredTop,
               true);
  }
  else if (filterEditor.getText().trim().isNotEmpty() && visibleRows.empty())
  {
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(cuedeck::u8s(u8"Nenhuma cue corresponde ao filtro (Esc limpa)."),
               list.getBounds().reduced(16, 24),
               juce::Justification::centredTop,
               true);
  }
  else if (! cues.empty() && visibleRows.empty())
  {
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(cuedeck::u8s(u8"Lista vazia após filtro (Esc limpa)."),
               list.getBounds().reduced(16, 24),
               juce::Justification::centredTop,
               true);
  }
  else if (filterEditor.getText().trim().isNotEmpty() && visibleRows.empty())
  {
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(cuedeck::u8s(u8"Nenhuma cue corresponde ao filtro (Esc limpa)."),
               list.getBounds().reduced(16, 24),
               juce::Justification::centredTop,
               true);
  }
}

void CuesView::resized()
{
  auto area = getLocalBounds().reduced(18, 14);
  auto heading = area.removeFromTop(32);
  newButton.setBounds(heading.removeFromRight(110));
  heading.removeFromRight(8);
  moreButton.setBounds(heading.removeFromRight(92));
  titleLabel.setBounds(heading);
  area.removeFromTop(14);
  filterEditor.setBounds(area.removeFromTop(32));
  area.removeFromTop(6);
  area.removeFromTop(26);
  auto controls = area.removeFromBottom(84);
  selectionLabel.setBounds(controls.removeFromTop(26));
  controls.removeFromTop(8);
  const int actionWidth = juce::jmax(1, controls.getWidth() / 5);
  for (auto* button : { &playButton, &pauseButton, &stopButton, &loopButton, &prepareButton })
    button->setBounds(controls.removeFromLeft(actionWidth).withHeight(34).reduced(3, 0));
  area.removeFromBottom(12);
  list.setBounds(area);
}

void CuesView::showCueMenu()
{
  showCueMenuForIndex(selectedIndex, &moreButton);
}

void CuesView::showCueMenuForIndex(int cueIndex, juce::Component* anchor)
{
  if (! juce::isPositiveAndBelow(cueIndex, (int) cues.size())) return;
  const auto id = cues[(size_t) cueIndex].id;
  juce::PopupMenu menu;
  menu.addItem(1, "Renomear", ! liveShowHint);
  menu.addItem(2, "Duplicar", ! liveShowHint);
  menu.addSeparator();
  menu.addItem(3, "Mover para cima", ! liveShowHint && cueIndex > 0);
  menu.addItem(4, "Mover para baixo", ! liveShowHint && cueIndex + 1 < (int) cues.size());
  menu.addSeparator();
  menu.addItem(5, "Eliminar cue", ! liveShowHint);
  if (! liveShowHint && fileWarningFor(cues[(size_t) cueIndex]).isNotEmpty())
  {
    menu.addSeparator();
    menu.addItem(6, cuedeck::u8s(u8"Atribuir ficheiro…"), true);
  }
  auto options = juce::PopupMenu::Options();
  if (anchor != nullptr)
    options = options.withTargetComponent(anchor);
  menu.showMenuAsync(options,
    [safe = juce::Component::SafePointer<CuesView>(this), id](int result)
    {
      if (safe == nullptr || safe->liveShowHint) return;
      int index = -1;
      for (int i = 0; i < (int) safe->cues.size(); ++i)
        if (safe->cues[(size_t) i].id == id) { index = i; break; }
      if (index < 0) return;
      if (result == 1 && safe->onRenameCue) safe->onRenameCue(index);
      if (result == 2 && safe->onDuplicateCue) safe->onDuplicateCue(index);
      if (result == 3 && safe->onMoveCue) safe->onMoveCue(index, -1);
      if (result == 4 && safe->onMoveCue) safe->onMoveCue(index, 1);
      if (result == 5 && safe->onDeleteCue) safe->onDeleteCue(index);
      if (result == 6 && safe->onAssignMedia) safe->onAssignMedia(index);
    });
}

void CuesView::rebuildVisibleRows()
{
  visibleRows.clear();
  const auto q = filterEditor.getText().trim();
  for (int i = 0; i < (int) cues.size(); ++i)
  {
    if (q.isEmpty())
    {
      visibleRows.push_back(i);
      continue;
    }
    const auto& cue = cues[(size_t) i];
    const auto hay = (cue.number + " " + cue.name + " " + cue.notes + " "
                      + typeLabelFor(cue) + " " + cue.type).toLowerCase();
    if (hay.contains(q.toLowerCase()))
      visibleRows.push_back(i);
  }

  if (q.isEmpty())
  {
    titleLabel.setText(liveShowHint
                         ? cuedeck::u8s(u8"Cues · Espetáculo")
                         : cuedeck::u8s(u8"Lista de cues"),
                       juce::dontSendNotification);
  }
  else
  {
    titleLabel.setText(cuedeck::u8s(u8"Cues — filtro: ")
                         + juce::String((int) visibleRows.size()) + "/"
                         + juce::String((int) cues.size()),
                       juce::dontSendNotification);
  }
}

void CuesView::setPrefetchHint(const juce::String& hint)
{
  if (prefetchHint == hint)
    return;
  prefetchHint = hint;
  repaint();
}

void CuesView::setShowLiveHint(bool liveShow)
{
  if (liveShowHint == liveShow)
    return;
  liveShowHint = liveShow;
  rebuildVisibleRows();
}

int CuesView::cueIndexForRow(int visibleRow) const
{
  if (! juce::isPositiveAndBelow(visibleRow, (int) visibleRows.size()))
    return -1;
  return visibleRows[(size_t) visibleRow];
}

int CuesView::rowForCueIndex(int cueIndex) const
{
  for (int i = 0; i < (int) visibleRows.size(); ++i)
    if (visibleRows[(size_t) i] == cueIndex)
      return i;
  return -1;
}

void CuesView::scrollToPlayingCueKeepStandby()
{
  for (const auto& v : voices)
  {
    if (! v.playing && ! v.paused)
      continue;
    for (int i = 0; i < (int) cues.size(); ++i)
    {
      if (cues[(size_t) i].id != v.cueId)
        continue;
      const int row = rowForCueIndex(i);
      if (row >= 0)
        list.scrollToEnsureRowIsOnscreen(row);
      return;
    }
  }
}

bool CuesView::hasOffscreenPlayingCue(juce::String& outHint) const
{
  outHint.clear();
  const int first = list.getRowContainingPosition(0, 1);
  const int last = list.getRowContainingPosition(0, juce::jmax(1, list.getHeight() - 2));
  for (const auto& v : voices)
  {
    if (! v.playing && ! v.paused)
      continue;
    for (int i = 0; i < (int) cues.size(); ++i)
    {
      if (cues[(size_t) i].id != v.cueId)
        continue;
      const int row = rowForCueIndex(i);
      if (row < 0)
        continue;
      if (row < first || row > last)
      {
        const double rem = juce::jmax(0.0, v.lengthSec - v.positionSec);
        const int total = (int) std::floor(rem + 0.5);
        outHint = cues[(size_t) i].number + cuedeck::u8s(u8" · \u2212")
                  + juce::String::formatted("%d:%02d", total / 60, total % 60)
                  + (row > last ? " ↓" : " ↑");
        return true;
      }
    }
  }
  return false;
}

void CuesView::refresh(const std::vector<cuedeck::persistence::CueDefinition>& nextCues,
                       int nextSelected,
                       const std::vector<cuedeck::audio::VoiceSnapshot>& nextVoices)
{
  cues = nextCues;
  voices = nextVoices;
  selectedIndex = nextSelected;
  updateActionState();
  const juce::ScopedValueSetter<bool> selectionGuard(suppressCallback, true);
  juce::String signature;
  for (const auto& cue : cues) signature += cue.id + "|" + cue.number + "|" + cue.name + "|" + cue.notes + "|" + cue.type + "\n";
  if (signature != listSignature)
  {
    listSignature = signature;
    rebuildVisibleRows();
    list.updateContent();
  }
  suppressCallback = true;
  const int row = rowForCueIndex(selectedIndex);
  if (row != list.getSelectedRow())
  {
    if (row >= 0) list.selectRow(row, false, true);
    else list.deselectAllRows();
  }
  suppressCallback = false;
  list.repaint();
}

void CuesView::updateActionState()
{
  const bool selected = juce::isPositiveAndBelow(selectedIndex, (int) cues.size());
  newButton.setEnabled(! liveShowHint);
  moreButton.setEnabled(selected && ! liveShowHint);
  prepareButton.setEnabled(selected);
  selectionLabel.setText(selected
                           ? (cuedeck::u8s(u8"Seleccionada · ")
                              + cues[(size_t) selectedIndex].number + "  "
                              + cues[(size_t) selectedIndex].name)
                           : cuedeck::u8s(u8"Seleccione uma cue para trabalhar"),
                         juce::dontSendNotification);
  playButton.setEnabled(selected);
  bool active = false;
  if (selected)
    for (const auto& voice : voices) active = active || voice.cueId == cues[(size_t) selectedIndex].id;
  bool paused = false;
  if (selected)
    for (const auto& voice : voices) if (voice.cueId == cues[(size_t) selectedIndex].id && ! voice.playing) paused = true;
  pauseButton.setButtonText(paused ? "Retomar" : "Pausar");
  pauseButton.setEnabled(active);
  stopButton.setEnabled(active);
  loopButton.setEnabled(selected && (active || ! liveShowHint) && cues[(size_t) selectedIndex].type.equalsIgnoreCase("Audio"));
  bool loop = selected && cues[(size_t) selectedIndex].loop;
  if (selected)
    for (const auto& voice : voices) if (voice.cueId == cues[(size_t) selectedIndex].id) { loop = voice.loop; break; }
  loopButton.setToggleState(loop, juce::dontSendNotification);
}

void CuesView::setStandbyIndex(int index)
{
  if (standbyIndex == index)
    return;
  standbyIndex = index;
  list.repaint();

}

juce::String CuesView::getTooltipForRow(int row)
{
  if (! juce::isPositiveAndBelow(row, (int) visibleRows.size()))
    return {};
  const int cueIndex = visibleRows[(size_t) row];
  if (! juce::isPositiveAndBelow(cueIndex, (int) cues.size()))
    return {};
  const auto& cue = cues[(size_t) cueIndex];
  juce::String tip = cue.number + cuedeck::u8s(u8" · ") + typeLabelFor(cue)
                     + cuedeck::u8s(u8" — ") + cue.name;
  if (cue.notes.trim().isNotEmpty())
    tip += "\n" + cue.notes.trim();
  tip += "\n" + cuedeck::u8s(u8"Saídas: ") + outputLabelFor(cue);
  const auto warn = fileWarningFor(cue);
  if (warn.isNotEmpty())
  {
    tip += "\n(" + warn + ")";
    if (! liveShowHint)
      tip += "\n" + cuedeck::u8s(u8"Clique no aviso ou botão direito → Atribuir ficheiro…");
  }
  tip += "\n" + cuedeck::u8s(u8"Botão direito: editar, duplicar, eliminar…");
  return tip;
}

int CuesView::getNumRows()
{
  return (int) visibleRows.size();
}

CuesView::ColumnLayout CuesView::layoutColumns(int width) const
{
  ColumnLayout c;
  const int pad = 8;
  const int gap = 6;
  c.numX = pad;
  c.numW = 40;
  c.typeW = width < 650 ? 0 : juce::jlimit(48, 160, prefTypeW);
  c.transW = 0;
  c.outW = width < 760 ? 0 : juce::jlimit(60, 200, prefOutW);
  c.remainW = 0;
  c.durW = juce::jlimit(48, 140, prefDurW);
  c.stateW = width < 500 ? juce::jlimit(70, 160, prefStateW)
                         : juce::jlimit(80, 220, prefStateW);

  const int gaps = gap * 7;
  const int fixed = c.numW + c.typeW + c.stateW + c.durW + c.remainW + c.outW + c.transW;
  int nameW = width - pad * 2 - fixed - gaps;
  // Preferência de Nome: não deixar abaixo do mínimo preferido se houver espaço.
  nameW = juce::jmax(nameW, juce::jmin(prefNameW, juce::jmax(40, width / 4)));
  if (nameW < 56)
  {
    c.stateW = juce::jmax(70, c.stateW - (56 - nameW));
    nameW = width - pad * 2 - (c.numW + c.typeW + c.stateW + c.durW + c.remainW + c.outW + c.transW) - gaps;
  }

  c.nameW = juce::jmax(40, nameW);
  c.typeX = c.numX + c.numW + gap;
  c.nameX = c.typeX + c.typeW + gap;
  c.stateX = c.nameX + c.nameW + gap;
  c.durX = c.stateX + c.stateW + gap;
  c.remainX = c.durX + c.durW + gap;
  c.outX = c.remainX + c.remainW + gap;
  c.transX = c.outX + c.outW + gap;
  return c;
}

juce::Rectangle<int> CuesView::headerHitArea() const
{
  return lastHeaderBounds;
}

int CuesView::resizeHandleAt(int xInHeader) const
{
  if (lastHeaderBounds.isEmpty())
    return -1;
  const auto cols = layoutColumns(lastHeaderBounds.getWidth());
  const int hit = 4;
  auto nearEdge = [&](int edgeX) { return std::abs(xInHeader - edgeX) <= hit; };
  // Divisórias à direita de cada coluna redimensionável.
  if (cols.typeW > 0 && nearEdge(cols.typeX + cols.typeW))
    return 0; // Type
  if (nearEdge(cols.nameX + cols.nameW))
    return 1; // Name (ajusta prefNameW / empurra state)
  if (nearEdge(cols.stateX + cols.stateW))
    return 2;
  if (nearEdge(cols.durX + cols.durW))
    return 3;
  if (cols.outW > 0 && nearEdge(cols.outX + cols.outW))
    return 4;
  return -1;
}

void CuesView::mouseMove(const juce::MouseEvent& e)
{
  if (! headerHitArea().contains(e.getPosition()))
  {
    setMouseCursor(juce::MouseCursor::NormalCursor);
    return;
  }
  const int localX = e.x - headerHitArea().getX();
  setMouseCursor(resizeHandleAt(localX) >= 0 ? juce::MouseCursor::LeftRightResizeCursor
                                             : juce::MouseCursor::NormalCursor);
}

void CuesView::mouseDown(const juce::MouseEvent& e)
{
  if (! headerHitArea().contains(e.getPosition()))
  {
    resizingHandle = -1;
    return;
  }
  const int localX = e.x - headerHitArea().getX();
  resizingHandle = resizeHandleAt(localX);
  resizeStartX = e.x;
  if (resizingHandle == 0) resizeStartWidth = prefTypeW;
  else if (resizingHandle == 1) resizeStartWidth = prefNameW;
  else if (resizingHandle == 2) resizeStartWidth = prefStateW;
  else if (resizingHandle == 3) resizeStartWidth = prefDurW;
  else if (resizingHandle == 4) resizeStartWidth = prefOutW;
}

void CuesView::mouseDrag(const juce::MouseEvent& e)
{
  if (resizingHandle < 0)
    return;
  const int delta = e.x - resizeStartX;
  const int next = juce::jlimit(48, 320, resizeStartWidth + delta);
  if (resizingHandle == 0) prefTypeW = next;
  else if (resizingHandle == 1) prefNameW = next;
  else if (resizingHandle == 2) prefStateW = next;
  else if (resizingHandle == 3) prefDurW = next;
  else if (resizingHandle == 4) prefOutW = next;
  repaint();
  list.repaint();
}

void CuesView::mouseUp(const juce::MouseEvent&)
{
  if (resizingHandle >= 0)
    saveColumnWidths();
  resizingHandle = -1;
}

void CuesView::loadColumnWidths()
{
  const auto file = cuedeck::app::AppPaths::roamingRoot().getChildFile("list-columns.json");
  if (! file.existsAsFile())
    return;
  const auto parsed = juce::JSON::parse(file);
  if (auto* obj = parsed.getDynamicObject())
  {
    if (obj->hasProperty("typeW"))
      prefTypeW = juce::jlimit(48, 160, (int) obj->getProperty("typeW"));
    if (obj->hasProperty("nameW"))
      prefNameW = juce::jlimit(80, 480, (int) obj->getProperty("nameW"));
    if (obj->hasProperty("stateW"))
      prefStateW = juce::jlimit(70, 220, (int) obj->getProperty("stateW"));
    if (obj->hasProperty("durW"))
      prefDurW = juce::jlimit(48, 140, (int) obj->getProperty("durW"));
    if (obj->hasProperty("outW"))
      prefOutW = juce::jlimit(60, 200, (int) obj->getProperty("outW"));
  }
}

void CuesView::saveColumnWidths() const
{
  auto* obj = new juce::DynamicObject();
  obj->setProperty("typeW", prefTypeW);
  obj->setProperty("nameW", prefNameW);
  obj->setProperty("stateW", prefStateW);
  obj->setProperty("durW", prefDurW);
  obj->setProperty("outW", prefOutW);
  cuedeck::app::AppPaths::ensureDirectory(cuedeck::app::AppPaths::roamingRoot());
  cuedeck::app::AppPaths::roamingRoot().getChildFile("list-columns.json")
    .replaceWithText(juce::JSON::toString(juce::var(obj), true));
}

void CuesView::paintHeader(juce::Graphics& g, juce::Rectangle<int> area) const
{
  const auto cols = layoutColumns(area.getWidth());
  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(11.0f, juce::Font::bold));

  auto draw = [&](int x, int w, const juce::String& t)
  {
    g.drawText(t, area.getX() + x, area.getY(), w, area.getHeight(),
               juce::Justification::centredLeft, false);
  };

  draw(cols.numX, cols.numW, cuedeck::u8s(u8"Nº"));
  draw(cols.typeX, cols.typeW, "Tipo");
  draw(cols.nameX, cols.nameW, "Nome");
  draw(cols.stateX, cols.stateW, "Estado");
  draw(cols.durX, cols.durW, "Tempo");
  draw(cols.remainX, cols.remainW, "Restante");
  draw(cols.outX, cols.outW, cuedeck::u8s(u8"Saída"));
  draw(cols.transX, cols.transW, cuedeck::u8s(u8"Transição"));
}

void CuesView::paintListBoxItem(int rowNumber,
                                juce::Graphics& g,
                                int width,
                                int height,
                                bool /*rowIsSelected*/)
{
  const int cueIndex = cueIndexForRow(rowNumber);
  if (! juce::isPositiveAndBelow(cueIndex, (int) cues.size()))
    return;

  const auto& cue = cues[(size_t) cueIndex];
  const auto* voice = findVoiceForCue(cue.id);
  const bool playing = voice != nullptr && voice->playing;
  const bool selected = cueIndex == selectedIndex;
  const bool standby = cueIndex == standbyIndex;

  auto bounds = juce::Rectangle<float>(0.0f, 1.0f, (float) width, (float) height - 2.0f);
  const auto warning = fileWarningFor(cue);
  g.setColour(selected ? tokens::accent.withAlpha(0.13f) : tokens::panel);
  g.fillRect(bounds);
  if (selected)
  {
    g.setColour(tokens::accent);
    g.fillRect(0, 4, 3, height - 8);
  }
  g.setColour(tokens::border.withAlpha(0.35f));
  g.drawHorizontalLine(height - 1, 0.0f, (float) width);
  const auto cols = layoutColumns(width);
  const auto textColour = tokens::text;
  const auto secondary = tokens::textSecondary;
  g.setColour(standby ? tokens::warning : secondary);
  g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  g.drawText(cue.number, cols.numX, 0, cols.numW, height, juce::Justification::centredLeft);
  if (standby)
    g.fillEllipse((float) cols.numX - 7.0f, (float) height * 0.5f - 2.0f, 4.0f, 4.0f);
  if (cols.typeW > 0)
  {
    g.setColour(secondary);
    g.setFont(juce::FontOptions(11.0f));
    g.setColour(colourFromHex(cue.colourHex, tokens::accent));
    g.fillEllipse((float) cols.typeX, (float) height * 0.5f - 2.0f, 4.0f, 4.0f);
    g.setColour(secondary);
    g.drawText(typeLabelFor(cue), cols.typeX + 12, 0, cols.typeW - 12, height, juce::Justification::centredLeft, true);
  }

  // Nome. No marcador, o nome é a nota e ocupa a linha; não há ficheiro.
  g.setColour(textColour);
  g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
  if (isMarkerCue(cue))
  {
    g.drawText(cue.name,
               cols.nameX, 2, cols.nameW, height - 4,
               juce::Justification::centredLeft, true);
  }
  else
  {
    g.drawText(groupTitle(cue),
               cols.nameX, 2, cols.nameW, height / 2,
               juce::Justification::centredLeft, true);
    if (cue.mediaPath.isNotEmpty())
    {
      g.setColour(secondary);
      g.setFont(juce::FontOptions(11.0f));
      g.drawText(juce::File(cue.mediaPath).getFileName(),
                 cols.nameX, height / 2 - 2, cols.nameW, height / 2,
                 juce::Justification::centredLeft, true);
    }
  }

  // Sem ficheiro e ficheiro em falta ficam visíveis mesmo na standby ou na selecção.
  if (warning.isNotEmpty())
  {
    g.setColour(tokens::danger);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(warning,
               cols.stateX, 0, cols.stateW, height,
               juce::Justification::centredLeft, true);
  }
  else if (playing)
  {
    g.setColour(tokens::playing);
    const float cy = (float) height * 0.5f;
    juce::Path tri;
    tri.addTriangle(cols.stateX + 2.0f, cy - 6.0f,
                    cols.stateX + 2.0f, cy + 6.0f,
                    cols.stateX + 12.0f, cy);
    g.fillPath(tri);

    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("A reproduzir",
               cols.stateX + 16, 2, cols.stateW - 16, height / 2,
               juce::Justification::centredLeft, true);

    const float progress = (float) juce::jlimit(0.0, 1.0, voice->progress);
    auto bar = juce::Rectangle<float>((float) cols.stateX + 16.0f,
                                      (float) height * 0.62f,
                                      (float) cols.stateW - 20.0f,
                                      4.0f);
    g.setColour(tokens::border);
    g.fillRoundedRectangle(bar, 2.0f);
    g.setColour(tokens::playing);
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * progress), 2.0f);
  }
  else if (voice != nullptr)
  {
    g.setColour(tokens::warning);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText("Em pausa", cols.stateX, 0, cols.stateW, height, juce::Justification::centredLeft, true);
  }
  else if (const auto members = groupMembershipLabel(cue); members.isNotEmpty())
  {
    g.setColour(textColour);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(members,
               cols.stateX, 0, cols.stateW, height,
               juce::Justification::centredLeft, true);
  }
  else if (standby)
  {
    g.setColour(textColour);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(prefetchHint.isNotEmpty()
                 ? (cuedeck::u8s(u8"Preparada · ") + prefetchHint)
                 : cuedeck::u8s(u8"Preparada · GO"),
               cols.stateX, 0, cols.stateW, height,
               juce::Justification::centredLeft, true);
  }
  else
  {
    g.setColour(secondary);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(cuedeck::u8s(u8"—"),
               cols.stateX, 0, cols.stateW, height,
               juce::Justification::centredLeft, true);
  }

  // Duração / decorrido
  g.setColour(secondary);
  g.setFont(juce::FontOptions(12.0f));
  if (voice != nullptr && (playing || voice->paused))
  {
    g.drawText(formatDuration(voice->positionSec) + " / " + formatDuration(cue.durationSec),
               cols.durX, 0, cols.durW, height,
               juce::Justification::centredLeft, false);
  }
  else
  {
    g.drawText(formatDuration(cue.durationSec),
               cols.durX, 0, cols.durW, height,
               juce::Justification::centredLeft, false);
  }

  // Restante: conta atrás só enquanto esta cue está a tocar.
  g.setColour(playing ? tokens::playing : secondary);
  g.setFont(juce::FontOptions(12.0f, playing ? juce::Font::bold : juce::Font::plain));
  g.drawText(formatDuration(remainingSeconds(cue, voice, playing)),
             cols.remainX, 0, cols.remainW, height,
             juce::Justification::centredLeft, false);

  if (cols.outW > 0)
  {
    g.setColour(secondary);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(outputLabelFor(cue), cols.outX, 0, cols.outW, height, juce::Justification::centredLeft, true);
  }

  // Transição
  g.setColour(secondary);
  g.setFont(juce::FontOptions(11.0f));
  g.drawText(transitionLabelFor(cue),
             cols.transX, 0, cols.transW, height,
             juce::Justification::centredLeft, true);
}

void CuesView::listBoxItemClicked(int row, const juce::MouseEvent& e)
{
  const int cueIndex = cueIndexForRow(row);
  if (cueIndex < 0)
    return;

  if (e.mods.isPopupMenu())
  {
    if (selectedIndex != cueIndex)
    {
      selectedIndex = cueIndex;
      suppressCallback = true;
      list.selectRow(row, false, false);
      suppressCallback = false;
      updateActionState();
      if (onCueSelected)
        onCueSelected(cueIndex);
    }
    showCueMenuForIndex(cueIndex, nullptr);
    return;
  }

  // Clique no aviso «sem ficheiro» / «ficheiro em falta» → atribuir média.
  if (! liveShowHint && onAssignMedia
      && fileWarningFor(cues[(size_t) cueIndex]).isNotEmpty())
  {
    const auto cols = layoutColumns(list.getWidth());
    if (e.x >= cols.stateX && e.x < cols.stateX + cols.stateW)
      onAssignMedia(cueIndex);
  }
}

void CuesView::selectedRowsChanged(int lastRowSelected)
{
  if (suppressCallback || lastRowSelected < 0)
    return;
  const int cueIndex = cueIndexForRow(lastRowSelected);
  if (cueIndex < 0 || selectedIndex == cueIndex)
    return;
  selectedIndex = cueIndex;
  updateActionState();
  if (onCueSelected)
    onCueSelected(cueIndex);
}

bool CuesView::keyPressed(const juce::KeyPress& key, juce::Component*)
{
  if (key == juce::KeyPress('f', juce::ModifierKeys::ctrlModifier, 0))
  {
    filterEditor.grabKeyboardFocus();
    filterEditor.selectAll();
    return true;
  }
  if (key == juce::KeyPress::escapeKey && filterEditor.getText().isNotEmpty())
  {
    // Esc limpa o filtro mesmo com foco na lista (gesto de ensaio).
    filterEditor.clear();
    filterEditor.onTextChange();
    list.grabKeyboardFocus();
    return true;
  }
  if (key == juce::KeyPress('j', juce::ModifierKeys::ctrlModifier, 0)
      || key == juce::KeyPress(juce::KeyPress::homeKey, juce::ModifierKeys::ctrlModifier, 0))
  {
    // Ir à standby (índice real). Se o filtro a esconde, limpa o filtro.
    if (standbyIndex < 0 || standbyIndex >= (int) cues.size())
      return true;
    if (rowForCueIndex(standbyIndex) < 0)
    {
      filterEditor.clear();
      rebuildVisibleRows();
      list.updateContent();
    }
    const int row = rowForCueIndex(standbyIndex);
    if (row >= 0)
    {
      suppressCallback = true;
      list.selectRow(row, true, true);
      suppressCallback = false;
      selectedIndex = standbyIndex;
      if (onCueSelected)
        onCueSelected(standbyIndex);
      list.scrollToEnsureRowIsOnscreen(row);
    }
    return true;
  }
  if (key == juce::KeyPress('n', juce::ModifierKeys::ctrlModifier, 0) && onInsertBlankCue)
  {
    onInsertBlankCue();
    return true;
  }
  if (selectedIndex < 0 || selectedIndex >= (int) cues.size()) return false;
  if (key == juce::KeyPress::F2Key && onRenameCue) { onRenameCue(selectedIndex); return true; }
  if (key == juce::KeyPress::returnKey) { prepareCue(selectedIndex); return true; }
  if ((key == juce::KeyPress::deleteKey || key == juce::KeyPress::backspaceKey) && onDeleteCue)
  {
    onDeleteCue(selectedIndex);
    return true;
  }
  if (key == juce::KeyPress('d', juce::ModifierKeys::ctrlModifier, 0) && onDuplicateCue)
  {
    onDuplicateCue(selectedIndex);
    return true;
  }
  if (key == juce::KeyPress('n', juce::ModifierKeys::ctrlModifier, 0) && onInsertBlankCue)
  {
    onInsertBlankCue();
    return true;
  }
  if (key == juce::KeyPress('w', juce::ModifierKeys::ctrlModifier, 0) && onInsertWaitCue)
  {
    onInsertWaitCue();
    return true;
  }
  if (onMoveCue
      && (key == juce::KeyPress(juce::KeyPress::upKey, juce::ModifierKeys::altModifier, 0)
          || key == juce::KeyPress(juce::KeyPress::downKey, juce::ModifierKeys::altModifier, 0)))
  {
    onMoveCue(selectedIndex, key.isKeyCode(juce::KeyPress::upKey) ? -1 : 1);
    return true;
  }
  if (key == juce::KeyPress('m', juce::ModifierKeys::ctrlModifier, 0) && onInsertMarkerCue)
  {
    onInsertMarkerCue();
    return true;
  }
  if (key == juce::KeyPress('t', juce::ModifierKeys::ctrlModifier, 0) && onCycleTransition
      && selectedIndex >= 0)
  {
    onCycleTransition(selectedIndex);
    return true;
  }
  if (key == juce::KeyPress('r', juce::ModifierKeys::ctrlModifier, 0) && onRenumberCues)
  {
    onRenumberCues();
    return true;
  }
  if (key == juce::KeyPress('g', juce::ModifierKeys::ctrlModifier, 0) && onInsertGroupCue)
  {
    onInsertGroupCue();
    return true;
  }
  if (key == juce::KeyPress('l', juce::ModifierKeys::ctrlModifier, 0) && onInsertPlaylistCue)
  {
    onInsertPlaylistCue();
    return true;
  }
  if (key == juce::KeyPress('s', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onInsertSnapshotCue)
  {
    onInsertSnapshotCue();
    return true;
  }
  if (key == juce::KeyPress('f', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onInsertFadeCue)
  {
    onInsertFadeCue();
    return true;
  }
  if (key == juce::KeyPress('m', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onInsertMidiSendCue)
  {
    onInsertMidiSendCue();
    return true;
  }
  if (key == juce::KeyPress('c', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onInsertTimecodeCue)
  {
    onInsertTimecodeCue();
    return true;
  }
  if (key == juce::KeyPress('k', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onInsertStopCue)
  {
    onInsertStopCue();
    return true;
  }
  if (key == juce::KeyPress('p', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::altModifier, 0)
      && onInsertPauseCue)
  {
    onInsertPauseCue();
    return true;
  }
  if (key == juce::KeyPress('u', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onInsertResumeCue)
  {
    onInsertResumeCue();
    return true;
  }
  if (key == juce::KeyPress('g', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onCycleGroupMode && selectedIndex >= 0)
  {
    onCycleGroupMode(selectedIndex);
    return true;
  }
  if (key == juce::KeyPress('a', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onAppendCandidateChild)
  {
    onAppendCandidateChild();
    return true;
  }
  if (key == juce::KeyPress('x', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0)
      && onRemoveCandidateChild)
  {
    onRemoveCandidateChild();
    return true;
  }
  return false;
}

juce::String CuesView::formatDuration(double sec)
{
  sec = juce::jmax(0.0, sec);
  const int totalTenths = (int) std::llround(sec * 10.0);
  const int mins = totalTenths / 600;
  const int secs = (totalTenths / 10) % 60;
  const int tenths = totalTenths % 10;
  // Contadores de show: mm:ss sem décimas (plano §6).
  return juce::String::formatted("%02d:%02d", mins, secs);
}

double CuesView::remainingSeconds(const cuedeck::persistence::CueDefinition& cue,
                                  const cuedeck::audio::VoiceSnapshot* voice,
                                  bool playing)
{
  const double duration = juce::jmax(0.0, cue.durationSec);
  juce::ignoreUnused(playing);
  if (voice == nullptr)
    return duration;

  const double length = voice->lengthSec > 0.0 ? voice->lengthSec : duration;
  return juce::jmax(0.0, length - juce::jmax(0.0, voice->positionSec));
}

juce::String CuesView::transitionLabelFor(const cuedeck::persistence::CueDefinition& cue)
{
  const auto& key = cue.transition;
  if (key.isEmpty() || key.equalsIgnoreCase("Manual"))
    return "Manual";
  if (key.equalsIgnoreCase("AutoContinue") || key.equalsIgnoreCase("Auto-Continue"))
    return cuedeck::u8s(u8"Auto-continua");
  if (key.equalsIgnoreCase("AutoFollow") || key.equalsIgnoreCase("Auto-Follow")
      || key.equalsIgnoreCase("Follow"))
    return cuedeck::u8s(u8"Auto-segue");
  return key;
}

juce::String CuesView::fileWarningFor(const cuedeck::persistence::CueDefinition& cue)
{
  if (cue.type.equalsIgnoreCase("Timecode")) return "Desativada";
  if (omitsEmptyMediaWarning(cue)) return {};
  if (cue.mediaPath.isEmpty())
  {
    if (omitsEmptyMediaWarning(cue))
      return {};
    return cuedeck::u8s(u8"sem ficheiro");
  }

  const auto resolved = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
  if (! resolved.existsAsFile())
    return cuedeck::u8s(u8"ficheiro em falta");

  return {};
}

juce::String CuesView::typeLabelFor(const cuedeck::persistence::CueDefinition& cue)
{
  const auto key = cue.type.trim();
  if (key.isEmpty() || key.equalsIgnoreCase("Audio"))
    return cuedeck::u8s(u8"Áudio");
  if (key.equalsIgnoreCase("Group"))
    return "Grupo";
  if (key.equalsIgnoreCase("Wait"))
    return "Espera";
  if (key.equalsIgnoreCase("Fade"))
    return "Fade";
  if (key.equalsIgnoreCase("Stop"))
    return "Parar";
  if (key.equalsIgnoreCase("Pause"))
    return "Pausar";
  if (key.equalsIgnoreCase("Resume"))
    return "Retomar";
  if (key.equalsIgnoreCase("Playlist"))
    return "Lista";
  if (key.equalsIgnoreCase("Marker") || key.equalsIgnoreCase("Note") || key.equalsIgnoreCase("Memo"))
    return "Marcador";
  if (key.equalsIgnoreCase("Snapshot") || key.equalsIgnoreCase("Recall")
      || key.equalsIgnoreCase("SnapshotRecall"))
    return "Snapshot";
  if (key.equalsIgnoreCase("MidiSend"))
    return "MIDI";
  if (key.equalsIgnoreCase("Timecode"))
    return "TC";
  if (key.equalsIgnoreCase("OscSend"))
    return "OSC";
  return key;
}

juce::String CuesView::outputLabelFor(const cuedeck::persistence::CueDefinition& cue)
{
  if (cue.busSends.empty())
  {
    for (const auto& bus : outputBuses) if (bus.id == "bus.pa") return bus.name;
    return "PA";
  }

  juce::StringArray parts;
  for (const auto& s : cue.busSends)
  {
    for (const auto& bus : outputBuses)
      if (bus.id == s.busId) { parts.addIfNotAlreadyThere(bus.name); break; }
    if (std::any_of(outputBuses.begin(), outputBuses.end(), [&](const auto& bus) { return bus.id == s.busId; })) continue;
    auto id = s.busId.fromLastOccurrenceOf(".", false, false).toUpperCase();
    if (id.isEmpty())
      id = s.busId.toUpperCase();
    if (id == "PA")
      parts.addIfNotAlreadyThere("PA");
    else if (id == "PALCO")
      parts.addIfNotAlreadyThere("PALCO");
    else
      parts.addIfNotAlreadyThere(id);
  }
  return parts.joinIntoString(" + ");
}

const cuedeck::audio::VoiceSnapshot* CuesView::findVoiceForCue(const juce::String& cueName) const
{
  auto matches = [&](const cuedeck::audio::VoiceSnapshot& v)
  {
    return v.cueId == cueName;
  };

  for (const auto& v : voices)
    if (v.playing && matches(v))
      return &v;
  for (const auto& v : voices)
    if (matches(v))
      return &v;
  return nullptr;
}

void CuesView::prepareCue(int cueIndex)
{
  if (! juce::isPositiveAndBelow(cueIndex, (int) cues.size()))
    return;

  standbyIndex = cueIndex;
  list.repaint();
  if (onArmStandby)
    onArmStandby(cueIndex);
}

bool CuesView::canReorderByDrag() const
{
  // Com filtro activo a ordem visível ≠ ordem do projecto — só permitir sem filtro.
  return ! liveShowHint && filterEditor.getText().trim().isEmpty();
}

bool CuesView::isCueReorderDrag(const juce::String& description)
{
  return description.startsWith("cuedeck-cue:");
}

bool CuesView::isLibraryMediaDrag(const juce::String& description)
{
  return description.startsWith("cuedeck-media:");
}

juce::String CuesView::libraryPathFromDragDescription(const juce::String& description)
{
  if (! isLibraryMediaDrag(description))
    return {};
  // Prefixo exacto — não cortar em "C:" de caminhos Windows.
  return description.fromFirstOccurrenceOf("cuedeck-media:", false, false);
}

void CuesView::handleLibraryMediaDrop(const juce::DragAndDropTarget::SourceDetails& details)
{
  list.dragInsertRow = -1;
  if (liveShowHint || onAssignLibraryPath == nullptr)
    return;

  const auto path = libraryPathFromDragDescription(details.description.toString());
  if (path.isEmpty())
    return;

  const int row = list.getRowContainingPosition(details.localPosition.x, details.localPosition.y);
  int cueIndex = cueIndexForRow(row);
  if (cueIndex < 0 && juce::isPositiveAndBelow(selectedIndex, (int) cues.size()))
    cueIndex = selectedIndex;
  // Projecto sem cues / sem selecção: index -1 → o handler cria cue Áudio e atribui.
  onAssignLibraryPath(cueIndex, path);
}

bool CuesView::isInterestedInFileDrag(const juce::StringArray& files)
{
  if (liveShowHint || onAssignExternalFile == nullptr)
    return false;
  for (const auto& f : files)
  {
    const auto ext = juce::File(f).getFileExtension().toLowerCase();
    if (cuedeck::media::MediaImporter::isSupportedExtension(ext))
      return true;
  }
  return false;
}

void CuesView::filesDropped(const juce::StringArray& files, int x, int y)
{
  if (liveShowHint || onAssignExternalFile == nullptr || files.isEmpty())
    return;
  // x/y são relativos a CuesView — converter para a ListBox.
  const auto listPos = list.getLocalPoint(this, juce::Point<int>(x, y));
  const int row = list.getRowContainingPosition(listPos.x, listPos.y);
  int cueIndex = cueIndexForRow(row);
  if (cueIndex < 0 && juce::isPositiveAndBelow(selectedIndex, (int) cues.size()))
    cueIndex = selectedIndex;
  onAssignExternalFile(cueIndex, files[0]);
}

int CuesView::cueIndexFromDragDescription(const juce::var& description) const
{
  const auto text = description.toString();
  if (! isCueReorderDrag(text))
    return -1;
  const auto cueId = text.fromFirstOccurrenceOf("cuedeck-cue:", false, false);
  for (int i = 0; i < (int) cues.size(); ++i)
    if (cues[(size_t) i].id == cueId)
      return i;
  return -1;
}

juce::var CuesView::getDragSourceDescription(const juce::SparseSet<int>& rowsToDescribe)
{
  if (! canReorderByDrag() || rowsToDescribe.size() != 1)
    return {};
  const int row = rowsToDescribe[0];
  const int cueIndex = cueIndexForRow(row);
  if (cueIndex < 0)
    return {};
  return juce::var("cuedeck-cue:" + cues[(size_t) cueIndex].id);
}

bool CuesView::mayDragToExternalWindows() const
{
  // Reordenação interna: não arrastar cues para fora da aplicação.
  return false;
}

void CuesView::handleCueReorderDragMove(const juce::DragAndDropTarget::SourceDetails& details)
{
  if (! canReorderByDrag())
  {
    list.dragInsertRow = -1;
    return;
  }
  const auto pos = details.localPosition;
  const int insertRow = list.getInsertionIndexForPosition(pos.x, pos.y);
  if (insertRow == list.dragInsertRow)
    return;
  list.dragInsertRow = insertRow;
  list.repaint();
}

void CuesView::handleCueReorderDrop(const juce::DragAndDropTarget::SourceDetails& details)
{
  list.dragInsertRow = -1;
  if (! canReorderByDrag() || ! onMoveCueToIndex)
    return;

  const int fromCueIndex = cueIndexFromDragDescription(details.description);
  if (fromCueIndex < 0)
    return;

  const auto pos = details.localPosition;
  const int insertRow = list.getInsertionIndexForPosition(pos.x, pos.y);
  if (insertRow < 0)
    return;

  const int fromVisibleRow = rowForCueIndex(fromCueIndex);
  if (fromVisibleRow >= 0 && (insertRow == fromVisibleRow || insertRow == fromVisibleRow + 1))
    return;

  onMoveCueToIndex(fromCueIndex, insertRow);
}

void CuesView::paintCueReorderInsertLine(juce::Graphics& g) const
{
  if (list.dragInsertRow < 0 || ! canReorderByDrag())
    return;

  // Em método const: usar o modelo filtrado, não ListBox::getNumRows (inexistente).
  const int numRows = (int) visibleRows.size();
  int lineY = 0;
  if (numRows <= 0)
    return;

  if (list.dragInsertRow >= numRows)
    lineY = list.getRowPosition(numRows - 1, true).getBottom();
  else
    lineY = list.getRowPosition(list.dragInsertRow, true).getY();

  g.setColour(tokens::accent);
  const int pad = 6;
  g.fillRect(pad, lineY - 1, list.getVisibleContentWidth() - pad * 2, 2);
}

}

#include "ui/views/CuesView.h"
#include "app/Utf8.h"

#include "media/MediaLibrary.h"
#include "ui/LookAndFeelTokens.h"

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

  titleLabel.setText(cuedeck::u8s(u8"Cues — Operação de espetáculo"), juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  filterEditor.setTextToShowWhenEmpty(cuedeck::u8s(u8"Filtrar nº / nome / tipo / notas (Ctrl+F)"), textSecondary);
  filterEditor.setTooltip(cuedeck::u8s(
      u8"Ctrl+F foca o filtro. Enter com nº exacto arma standby. Esc limpa. Ctrl+J salta à standby (limpa filtro se estiver escondida)."));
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
      armStandbyFromNumber(i);
      list.scrollToEnsureRowIsOnscreen(row);
      list.grabKeyboardFocus();
      return;
    }
  };
  filterEditor.addKeyListener(this);
  addAndMakeVisible(filterEditor);

  list.setColour(juce::ListBox::backgroundColourId, panel);
  list.setColour(juce::ListBox::outlineColourId, border);
  list.setRowHeight(48);
  list.setOutlineThickness(0);
  list.addKeyListener(this);
  addAndMakeVisible(list);
}

CuesView::~CuesView()
{
  filterEditor.removeKeyListener(this);
  list.removeKeyListener(this);
}

void CuesView::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);

  auto headerArea = getLocalBounds().reduced(12, 8);
  headerArea.removeFromTop(28);
  headerArea.removeFromTop(4);
  headerArea.removeFromTop(26); // filtro
  headerArea.removeFromTop(4);
  auto colHeader = headerArea.removeFromTop(22);
  paintHeader(g, colHeader);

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
}

void CuesView::resized()
{
  auto area = getLocalBounds().reduced(12, 8);
  titleLabel.setBounds(area.removeFromTop(26));
  area.removeFromTop(4);
  filterEditor.setBounds(area.removeFromTop(26));
  area.removeFromTop(4);
  area.removeFromTop(22); // espaço do cabeçalho de colunas (pintado)
  area.removeFromTop(4);
  list.setBounds(area);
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
                         ? cuedeck::u8s(u8"Cues — Espetáculo (edição limitada)")
                         : cuedeck::u8s(u8"Cues — Operação de espetáculo"),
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

void CuesView::refresh(const std::vector<cuedeck::persistence::CueDefinition>& nextCues,
                       int nextSelected,
                       const std::vector<cuedeck::audio::VoiceSnapshot>& nextVoices)
{
  cues = nextCues;
  voices = nextVoices;
  selectedIndex = nextSelected;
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
  repaint();
}

void CuesView::setStandbyIndex(int index)
{
  if (standbyIndex == index)
    return;
  standbyIndex = index;
  list.repaint();
  // Em show: manter a standby visível após GO/autofollow (respeita filtro).
  if (index >= 0)
  {
    const int row = rowForCueIndex(index);
    if (row >= 0)
      list.scrollToEnsureRowIsOnscreen(row);
  }
}

juce::String CuesView::getTooltipForRow(int row)
{
  if (! juce::isPositiveAndBelow(row, (int) visibleRows.size()))
    return {};
  const int cueIndex = visibleRows[(size_t) row];
  if (! juce::isPositiveAndBelow(cueIndex, (int) cues.size()))
    return {};
  const auto& cue = cues[(size_t) cueIndex];
  juce::String tip = cue.number + " · " + typeLabelFor(cue) + " — " + cue.name;
  if (cue.notes.trim().isNotEmpty())
    tip += "\n" + cue.notes.trim();
  const auto warn = fileWarningFor(cue);
  if (warn.isNotEmpty())
    tip += "\n(" + warn + ")";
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
  c.typeW = 78;
  c.transW = 108;
  c.outW = 68;
  c.remainW = 70;
  c.durW = 70;
  c.stateW = juce::jlimit(148, 176, width / 5);

  const int gaps = gap * 7;
  const int fixed = c.numW + c.typeW + c.stateW + c.durW + c.remainW + c.outW + c.transW;
  int nameW = width - pad * 2 - fixed - gaps;
  if (nameW < 56)
  {
    c.stateW = juce::jmax(136, c.stateW - (56 - nameW));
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
  draw(cols.durX, cols.durW, cuedeck::u8s(u8"Duração"));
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
  const auto* voice = findVoiceForCue(cue.name);
  const bool playing = voice != nullptr && voice->playing;
  const bool selected = cueIndex == selectedIndex;
  const bool standby = cueIndex == standbyIndex;

  auto bounds = juce::Rectangle<float>(0.0f, 1.0f, (float) width, (float) height - 2.0f);
  const auto warning = fileWarningFor(cue);
  // Ciano = cue que o GO dispara. A selecção do inspector é o contorno, à parte.
  const bool standbyReady = standby && ! playing && warning.isEmpty();

  if (standbyReady)
  {
    g.setColour(tokens::accent);
    g.fillRoundedRectangle(bounds.reduced(2.0f), 6.0f);
  }
  else
  {
    g.setColour(rowNumber % 2 == 0 ? tokens::panel : tokens::surface);
    g.fillRoundedRectangle(bounds.reduced(2.0f), 6.0f);
  }

  if (standby && ! standbyReady)
  {
    g.setColour(tokens::warning);
    g.drawRoundedRectangle(bounds.reduced(3.0f), 6.0f, 2.0f);
  }

  if (selected)
  {
    const float inset = (standby && ! standbyReady) ? 6.0f : 3.0f;
    g.setColour(standbyReady ? tokens::background : tokens::blue);
    g.drawRoundedRectangle(bounds.reduced(inset), 6.0f, 2.0f);
  }

  const auto cols = layoutColumns(width);
  const auto textColour = standbyReady ? tokens::background : tokens::text;
  const auto secondary = standbyReady ? tokens::background.withAlpha(0.75f)
                                      : tokens::textSecondary;

  // Nº é o gesto de armar: contorno sempre, preenchimento quando já é a standby.
  auto numCell = juce::Rectangle<float>((float) cols.numX,
                                        (float) height * 0.5f - 11.0f,
                                        (float) juce::jmax(18, cols.numW - 6),
                                        22.0f);
  if (standby)
  {
    g.setColour(standbyReady ? tokens::background : tokens::warning);
    g.fillRoundedRectangle(numCell, 4.0f);
    g.setColour(standbyReady ? tokens::accent : tokens::background);
  }
  else
  {
    g.setColour(secondary);
    g.drawRoundedRectangle(numCell, 4.0f, 1.4f);
    g.setColour(textColour);
  }
  g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  g.drawText(cue.number, numCell.toNearestInt(), juce::Justification::centred, false);

  // Tipo: só o nome curto. Não desenha o comportamento dos outros tipos.
  {
    const auto typeLabel = typeLabelFor(cue);
    auto typeCell = juce::Rectangle<float>((float) cols.typeX,
                                           (float) height * 0.5f - 10.0f,
                                           (float) juce::jmax(24, cols.typeW - 4),
                                           20.0f);
    g.setColour(standbyReady ? tokens::background.withAlpha(0.35f) : tokens::border);
    g.drawRoundedRectangle(typeCell, 4.0f, 1.0f);
    g.setColour(textColour);
    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.drawText(typeLabel, typeCell.toNearestInt().reduced(4, 0), juce::Justification::centred, true);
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
    g.drawText("A REPRODUZIR",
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
    g.drawText(cuedeck::u8s(u8"pronta"),
               cols.stateX, 0, cols.stateW, height,
               juce::Justification::centredLeft, true);
  }
  else
  {
    g.setColour(secondary);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText("em espera",
               cols.stateX, 0, cols.stateW, height,
               juce::Justification::centredLeft, true);
  }

  // Duração
  g.setColour(secondary);
  g.setFont(juce::FontOptions(12.0f));
  g.drawText(formatDuration(cue.durationSec),
             cols.durX, 0, cols.durW, height,
             juce::Justification::centredLeft, false);

  // Restante: conta atrás só enquanto esta cue está a tocar.
  g.setColour(playing ? tokens::playing : secondary);
  g.setFont(juce::FontOptions(12.0f, playing ? juce::Font::bold : juce::Font::plain));
  g.drawText(formatDuration(remainingSeconds(cue, voice, playing)),
             cols.remainX, 0, cols.remainW, height,
             juce::Justification::centredLeft, false);

  // Saída (pill)
  const auto out = outputLabelFor(cue);
  auto pill = juce::Rectangle<float>((float) cols.outX,
                                     (float) height * 0.5f - 9.0f,
                                     (float) juce::jmin(cols.outW, 66),
                                     18.0f);
  const auto accent = colourFromHex(cue.colourHex, tokens::accent);
  g.setColour(standbyReady ? tokens::background.withAlpha(0.25f) : tokens::background);
  g.fillRoundedRectangle(pill, 4.0f);
  g.setColour(standbyReady ? tokens::background : accent);
  g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  g.drawText(out, pill.toNearestInt(), juce::Justification::centred, true);

  // Transição
  g.setColour(secondary);
  g.setFont(juce::FontOptions(11.0f));
  g.drawText(transitionLabelFor(cue),
             cols.transX, 0, cols.transW, height,
             juce::Justification::centredLeft, true);
}

void CuesView::listBoxItemClicked(int /*row*/, const juce::MouseEvent&)
{
  // O clique na linha só selecciona (selectedRowsChanged). Não dispara áudio.
  // A célula Nº é tratada por NumberArmTarget e não chega aqui.
}

void CuesView::selectedRowsChanged(int lastRowSelected)
{
  if (suppressCallback || lastRowSelected < 0)
    return;
  const int cueIndex = cueIndexForRow(lastRowSelected);
  if (cueIndex < 0 || selectedIndex == cueIndex)
    return;
  selectedIndex = cueIndex;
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
  if (selectedIndex < 0 || selectedIndex >= (int) cues.size())
    return false;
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
  return juce::String::formatted("%02d:%02d.%d", mins, secs, tenths);
}

double CuesView::remainingSeconds(const cuedeck::persistence::CueDefinition& cue,
                                  const cuedeck::audio::VoiceSnapshot* voice,
                                  bool playing)
{
  const double duration = juce::jmax(0.0, cue.durationSec);
  if (! playing || voice == nullptr)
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
    return "StopAll";
  if (key.equalsIgnoreCase("Pause"))
    return "PauseAll";
  if (key.equalsIgnoreCase("Resume"))
    return "ResumeAll";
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
    return "PA";

  juce::StringArray parts;
  for (const auto& s : cue.busSends)
  {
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
  // O motor usa labels cuedeck::u8s(u8"NN — Nome"); aceitar match exacto ou por sufixo/contém.
  auto matches = [&](const cuedeck::audio::VoiceSnapshot& v)
  {
    return v.label.equalsIgnoreCase(cueName)
           || v.label.endsWithIgnoreCase(cueName)
           || v.label.containsIgnoreCase(cuedeck::u8s(u8" — ") + cueName)
           || v.label.containsIgnoreCase(" - " + cueName);
  };

  for (const auto& v : voices)
    if (v.playing && matches(v))
      return &v;
  for (const auto& v : voices)
    if (matches(v))
      return &v;
  return nullptr;
}

void CuesView::armStandbyFromNumber(int cueIndex)
{
  if (! juce::isPositiveAndBelow(cueIndex, (int) cues.size()))
    return;

  standbyIndex = cueIndex;
  list.repaint();
  if (onArmStandby)
    onArmStandby(cueIndex);
}

CuesView::NumberArmTarget::NumberArmTarget(CuesView& ownerIn)
  : owner(ownerIn)
{
  setInterceptsMouseClicks(true, false);
  setRepaintsOnMouseActivity(false);
  setWantsKeyboardFocus(false);
  setMouseClickGrabsKeyboardFocus(false);
  setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void CuesView::NumberArmTarget::setRow(int nextRow)
{
  row = nextRow;
}

bool CuesView::NumberArmTarget::hitTest(int x, int y)
{
  if (y < 0 || y >= getHeight())
    return false;

  const auto cols = owner.layoutColumns(getWidth());
  return x >= cols.numX && x < cols.numX + cols.numW;
}

void CuesView::NumberArmTarget::mouseUp(const juce::MouseEvent& event)
{
  if (! event.mouseWasClicked() || event.mods.isPopupMenu())
    return;
  owner.armStandbyFromNumber(owner.cueIndexForRow(row));
}

juce::Component* CuesView::refreshComponentForRow(int rowNumber, bool, juce::Component* existing)
{
  if (! juce::isPositiveAndBelow(cueIndexForRow(rowNumber), (int) cues.size()))
  {
    delete existing;
    return nullptr;
  }

  auto* target = dynamic_cast<NumberArmTarget*>(existing);
  if (target == nullptr)
  {
    delete existing;
    target = new NumberArmTarget(*this);
  }

  target->setRow(rowNumber);
  return target;
}
}

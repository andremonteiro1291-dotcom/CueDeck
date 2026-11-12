#include "ui/views/CuesView.h"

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
}

CuesView::CuesView()
{
  using namespace tokens;

  titleLabel.setText("Cues — Operação de espetáculo", juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  list.setColour(juce::ListBox::backgroundColourId, panel);
  list.setColour(juce::ListBox::outlineColourId, border);
  list.setRowHeight(48);
  list.setOutlineThickness(0);
  addAndMakeVisible(list);
}

void CuesView::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);

  auto headerArea = getLocalBounds().reduced(12, 8);
  headerArea.removeFromTop(28);
  auto colHeader = headerArea.removeFromTop(22);
  paintHeader(g, colHeader);
}

void CuesView::resized()
{
  auto area = getLocalBounds().reduced(12, 8);
  titleLabel.setBounds(area.removeFromTop(26));
  area.removeFromTop(4);
  area.removeFromTop(22); // espaço do cabeçalho de colunas (pintado)
  area.removeFromTop(4);
  list.setBounds(area);
}

void CuesView::refresh(const std::vector<cuedeck::persistence::CueDefinition>& nextCues,
                       int nextSelected,
                       const std::vector<cuedeck::audio::VoiceSnapshot>& nextVoices)
{
  cues = nextCues;
  voices = nextVoices;
  selectedIndex = nextSelected;

  list.updateContent();

  suppressCallback = true;
  if (juce::isPositiveAndBelow(selectedIndex, (int) cues.size()))
    list.selectRow(selectedIndex, false, false);
  else
    list.deselectAllRows();
  suppressCallback = false;

  list.repaint();
  repaint();
}

int CuesView::getNumRows()
{
  return (int) cues.size();
}

CuesView::ColumnLayout CuesView::layoutColumns(int width) const
{
  ColumnLayout c;
  const int pad = 10;
  c.numX = pad;
  c.numW = 44;
  c.outW = 78;
  c.durW = 72;
  c.stateW = juce::jlimit(140, 200, width / 4);
  c.nameX = c.numX + c.numW + 8;
  c.outX = width - pad - c.outW;
  c.durX = c.outX - 8 - c.durW;
  c.stateX = c.durX - 8 - c.stateW;
  c.nameW = juce::jmax(80, c.stateX - 8 - c.nameX);
  return c;
}

void CuesView::paintHeader(juce::Graphics& g, juce::Rectangle<int> area) const
{
  const auto cols = layoutColumns(area.getWidth());
  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(11.0f, juce::Font::bold));

  auto draw = [&](int x, int w, const char* t)
  {
    g.drawText(t, area.getX() + x, area.getY(), w, area.getHeight(),
               juce::Justification::centredLeft, false);
  };

  draw(cols.numX, cols.numW, "Nº");
  draw(cols.nameX, cols.nameW, "Nome");
  draw(cols.stateX, cols.stateW, "Estado");
  draw(cols.durX, cols.durW, "Duração");
  draw(cols.outX, cols.outW, "Saída");
}

void CuesView::paintListBoxItem(int rowNumber,
                                juce::Graphics& g,
                                int width,
                                int height,
                                bool /*rowIsSelected*/)
{
  if (! juce::isPositiveAndBelow(rowNumber, (int) cues.size()))
    return;

  const auto& cue = cues[(size_t) rowNumber];
  const auto* voice = findVoiceForCue(cue.name);
  const bool playing = voice != nullptr && voice->playing;
  const bool ready = rowNumber == selectedIndex;

  auto bounds = juce::Rectangle<float>(0.0f, 1.0f, (float) width, (float) height - 2.0f);

  if (ready && ! playing)
  {
    g.setColour(tokens::accent);
    g.fillRoundedRectangle(bounds.reduced(2.0f), 6.0f);
  }
  else
  {
    g.setColour(rowNumber % 2 == 0 ? tokens::panel : tokens::surface);
    g.fillRoundedRectangle(bounds.reduced(2.0f), 6.0f);
  }

  const auto cols = layoutColumns(width);
  const auto textColour = (ready && ! playing) ? tokens::background : tokens::text;
  const auto secondary = (ready && ! playing) ? tokens::background.withAlpha(0.75f)
                                              : tokens::textSecondary;

  // Nº
  g.setColour(secondary);
  g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  g.drawText(cue.number,
             cols.numX, 0, cols.numW, height,
             juce::Justification::centredLeft, false);

  // Nome
  g.setColour(textColour);
  g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
  g.drawText(cue.name,
             cols.nameX, 2, cols.nameW, height / 2,
             juce::Justification::centredLeft, true);
  g.setColour(secondary);
  g.setFont(juce::FontOptions(11.0f));
  g.drawText(juce::File(cue.mediaPath).getFileName(),
             cols.nameX, height / 2 - 2, cols.nameW, height / 2,
             juce::Justification::centredLeft, true);

  // Estado
  if (playing)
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
  else if (ready)
  {
    g.setColour(tokens::background);
    g.fillEllipse((float) cols.stateX + 2.0f, (float) height * 0.5f - 6.0f, 12.0f, 12.0f);
    g.setColour(tokens::background.brighter(0.2f));
    juce::Path tri;
    const float cx = (float) cols.stateX + 8.0f;
    const float cy = (float) height * 0.5f;
    tri.addTriangle(cx - 3.0f, cy - 4.0f, cx - 3.0f, cy + 4.0f, cx + 4.0f, cy);
    g.fillPath(tri);

    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
    g.setColour(tokens::background);
    g.drawText("PRONTA",
               cols.stateX + 18, 0, cols.stateW - 18, height,
               juce::Justification::centredLeft, true);
  }
  else
  {
    const auto resolved = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
    const bool missing = ! resolved.existsAsFile();
    g.setColour(missing ? tokens::danger : tokens::textSecondary);
    g.drawEllipse((float) cols.stateX + 2.0f, (float) height * 0.5f - 6.0f, 12.0f, 12.0f, 1.5f);
    g.setFont(juce::FontOptions(11.0f, missing ? juce::Font::bold : juce::Font::plain));
    g.setColour(missing ? tokens::danger : tokens::text);
    g.drawText(missing ? "FICHEIRO EM FALTA" : "EM ESPERA",
               cols.stateX + 18, 0, cols.stateW - 18, height,
               juce::Justification::centredLeft, true);
  }

  // Duração
  g.setColour(secondary);
  g.setFont(juce::FontOptions(12.0f));
  g.drawText(formatDuration(cue.durationSec),
             cols.durX, 0, cols.durW, height,
             juce::Justification::centredLeft, false);

  // Saída (pill)
  const auto out = outputLabelFor(cue);
  auto pill = juce::Rectangle<float>((float) cols.outX,
                                     (float) height * 0.5f - 9.0f,
                                     (float) juce::jmin(cols.outW, 70),
                                     18.0f);
  const auto accent = colourFromHex(cue.colourHex, tokens::accent);
  g.setColour((ready && ! playing) ? tokens::background.withAlpha(0.25f) : tokens::background);
  g.fillRoundedRectangle(pill, 4.0f);
  g.setColour((ready && ! playing) ? tokens::background : accent);
  g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  g.drawText(out, pill.toNearestInt(), juce::Justification::centred, true);
}

void CuesView::listBoxItemClicked(int /*row*/, const juce::MouseEvent&)
{
  // Selecção tratada em selectedRowsChanged — sem disparo de áudio.
}

void CuesView::selectedRowsChanged(int lastRowSelected)
{
  if (suppressCallback || lastRowSelected < 0)
    return;
  if (selectedIndex == lastRowSelected)
    return;
  selectedIndex = lastRowSelected;
  if (onCueSelected)
    onCueSelected(lastRowSelected);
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
  // O motor usa labels "NN — Nome"; aceitar match exacto ou por sufixo/contém.
  auto matches = [&](const cuedeck::audio::VoiceSnapshot& v)
  {
    return v.label.equalsIgnoreCase(cueName)
           || v.label.endsWithIgnoreCase(cueName)
           || v.label.containsIgnoreCase(" — " + cueName)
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
}

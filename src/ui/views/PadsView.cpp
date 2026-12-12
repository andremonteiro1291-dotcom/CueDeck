#include "ui/views/PadsView.h"
#include "app/Utf8.h"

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

//==============================================================================
void PadsView::PadCell::setPad(const cuedeck::cues::PadDefinition& def,
                               bool playing,
                               float progress,
                               bool highlighted)
{
  pad = def;
  isPlaying = playing;
  playProgress = progress;
  isHighlighted = highlighted;
  hasPad_ = true;
  repaint();
}

void PadsView::PadCell::paint(juce::Graphics& g)
{
  auto bounds = getLocalBounds().toFloat().reduced(2.0f);
  if (! hasPad_)
  {
    g.setColour(tokens::surface.withAlpha(0.35f));
    g.fillRoundedRectangle(bounds, 8.0f);
    return;
  }

  g.setColour(tokens::surface);
  g.fillRoundedRectangle(bounds, 8.0f);

  const auto accent = colourFromHex(pad.colourHex, tokens::accent);
  {
    juce::Path clip;
    clip.addRoundedRectangle(bounds, 8.0f);
    juce::Graphics::ScopedSaveState save(g);
    g.reduceClipRegion(clip);
    g.setColour(accent);
    g.fillRect(bounds.getX(), bounds.getY(), bounds.getWidth(), 5.0f);
  }

  if (isHighlighted)
  {
    g.setColour(tokens::accent);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.5f), 8.0f, 2.5f);
  }
  else
  {
    g.setColour(tokens::border);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
  }

  auto content = getLocalBounds().reduced(10, 10);
  content.removeFromTop(2);

  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
  g.drawText(juce::String(pad.number),
             content.removeFromTop(16),
             juce::Justification::centredLeft,
             false);

  g.setColour(tokens::text);
  g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
  g.drawText(pad.name,
             content.removeFromTop(content.getHeight() - 40),
             juce::Justification::centred,
             true);

  {
    juce::String modeText;
    switch (pad.mode)
    {
      case cuedeck::cues::PadMode::Restart: modeText = cuedeck::u8s(u8"Reiniciar"); break;
      case cuedeck::cues::PadMode::Overlay: modeText = cuedeck::u8s(u8"Sobrepor"); break;
      case cuedeck::cues::PadMode::Toggle: modeText = cuedeck::u8s(u8"Tocar/parar"); break;
      case cuedeck::cues::PadMode::WhileHeld: modeText = cuedeck::u8s(u8"Enquanto premido"); break;
    }
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(10.0f));
    g.drawText(modeText, content.removeFromTop(14), juce::Justification::centred, true);
  }

  auto footer = content;
  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(11.0f));
  g.drawText(PadsView::formatDuration(pad.durationSec),
             footer.removeFromLeft(footer.getWidth() / 2),
             juce::Justification::centredLeft,
             false);

  auto pill = footer.withSizeKeepingCentre(juce::jmin(footer.getWidth(), 78), 18).toFloat();
  g.setColour(tokens::background);
  g.fillRoundedRectangle(pill, 4.0f);
  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  g.drawText(pad.outputLabel, pill.toNearestInt(), juce::Justification::centred, true);

  if (isPlaying)
  {
    auto barBg = getLocalBounds().toFloat().reduced(6.0f, 4.0f);
    barBg = barBg.removeFromBottom(5.0f);
    g.setColour(tokens::border);
    g.fillRoundedRectangle(barBg, 2.0f);
    g.setColour(tokens::playing);
    g.fillRoundedRectangle(barBg.withWidth(barBg.getWidth() * juce::jlimit(0.0f, 1.0f, playProgress)),
                           2.0f);
  }
}

juce::String PadsView::PadCell::getTooltip()
{
  if (! hasPad_)
    return {};
  juce::String tip = cuedeck::u8s(u8"Disparar «") + pad.name + cuedeck::u8s(u8"» — clique");
  if (pad.mediaPath.isNotEmpty())
    tip << cuedeck::u8s(u8" · ") << pad.mediaPath;
  else
    tip << cuedeck::u8s(u8" · sem media atribuída");
  tip << cuedeck::u8s(u8" · saída ") << (pad.outputLabel.isNotEmpty() ? pad.outputLabel : "?");
  return tip;
}

void PadsView::PadCell::mouseDown(const juce::MouseEvent&)
{
  if (hasPad_ && onTriggered)
    onTriggered();
}

void PadsView::PadCell::mouseUp(const juce::MouseEvent&)
{
  if (hasPad_ && onReleased)
    onReleased();
}

//==============================================================================
void PadsView::NowPlayingPanel::setVoices(const std::vector<cuedeck::audio::VoiceSnapshot>& v)
{
  voices = v;
  repaint();
}

void PadsView::NowPlayingPanel::paint(juce::Graphics& g)
{
  g.fillAll(tokens::panel);

  auto area = getLocalBounds().reduced(10, 6);
  if (voices.empty())
  {
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText(cuedeck::u8s(u8"Nenhuma voz activa — disparar um pad para reproduzir"),
               area, juce::Justification::centredTop, true);
    return;
  }

  for (const auto& v : voices)
  {
    auto card = area.removeFromTop(88).toFloat();
    area.removeFromTop(8);
    g.setColour(tokens::surface);
    g.fillRoundedRectangle(card, 8.0f);
    g.setColour(tokens::border);
    g.drawRoundedRectangle(card, 8.0f, 1.0f);

    auto inner = card.reduced(10.0f, 8.0f);
    g.setColour(tokens::text);
    g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
    g.drawText(v.label,
               inner.removeFromTop(20.0f).toNearestInt(),
               juce::Justification::centredLeft,
               true);

    g.setColour(v.playing ? tokens::playing : tokens::warning);
    const float cy = inner.getY() + 8.0f;
    juce::Path tri;
    tri.addTriangle(inner.getX(), cy - 5.0f, inner.getX(), cy + 5.0f, inner.getX() + 9.0f, cy);
    if (v.playing) g.fillPath(tri);
    else
    {
      g.fillRect(inner.getX(), cy - 5.0f, 3.0f, 10.0f);
      g.fillRect(inner.getX() + 6.0f, cy - 5.0f, 3.0f, 10.0f);
    }

    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(11.0f));
    const auto timeText = (v.playing ? juce::String() : cuedeck::u8s(u8"Em pausa · "))
                          + formatTime(v.positionSec) + " / " + formatTime(v.lengthSec)
                          + (v.loop ? cuedeck::u8s(u8" · Repetição") : cuedeck::u8s(u8" · Restante ") + formatTime(v.lengthSec - v.positionSec));
    g.drawText(timeText,
               (int) inner.getX() + 14, (int) inner.getY(), (int) inner.getWidth() - 14, 16,
               juce::Justification::centredLeft, true);

    inner.removeFromTop(22.0f);

    auto bar = inner.removeFromTop(6.0f);
    g.setColour(tokens::border);
    g.fillRoundedRectangle(bar, 3.0f);
    g.setColour(tokens::playing);
    g.fillRoundedRectangle(bar.withWidth(bar.getWidth() * (float) juce::jlimit(0.0, 1.0, v.progress)),
                           3.0f);

    inner.removeFromTop(8.0f);
    g.setColour(tokens::textSecondary);
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(v.outputLabel.isNotEmpty() ? v.outputLabel : v.busId,
               inner.toNearestInt(),
               juce::Justification::centredLeft,
               true);
  }
}

juce::String PadsView::NowPlayingPanel::formatTime(double sec)
{
  sec = juce::jmax(0.0, sec);
  const int total = (int) std::llround(sec);
  return juce::String::formatted("%02d:%02d", total / 60, total % 60);
}

//==============================================================================
void PadsView::setShowLiveHint(bool liveShow)
{
  titleLabel.setText(liveShow
                       ? cuedeck::u8s(u8"Pads (Espetáculo — disparo OK; media bloqueada)")
                       : cuedeck::u8s(u8"Pads de disparo tátil"),
                     juce::dontSendNotification);
}

PadsView::PadsView()
{
  using namespace tokens;

  titleLabel.setText(cuedeck::u8s(u8"Pads de disparo tátil"), juce::dontSendNotification);
  titleLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(titleLabel);

  padsHelpLabel.setText(cuedeck::u8s(u8"Clique = disparo · páginas nos separadores · media via Ficheiro no pad seleccionado"),
                        juce::dontSendNotification);
  padsHelpLabel.setTooltip(cuedeck::u8s(
      u8"Em Espetáculo o disparo continua; atribuir/trocar media só em Ensaio."));
  padsHelpLabel.setFont(juce::FontOptions(12.0f));
  padsHelpLabel.setColour(juce::Label::textColourId, textSecondary);
  padsHelpLabel.setJustificationType(juce::Justification::centredRight);
  addAndMakeVisible(padsHelpLabel);

  for (int i = 0; i < kPadCount; ++i)
  {
    pads[i].onTriggered = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()))
        return;
      if (onPadTriggered)
        onPadTriggered(pagePads[(size_t) i]);
    };
    pads[i].onReleased = [this, i]
    {
      if (! juce::isPositiveAndBelow(i, (int) pagePads.size()))
        return;
      if (onPadReleased)
        onPadReleased(pagePads[(size_t) i]);
    };
    addAndMakeVisible(pads[i]);
  }

  nowPlayingHeader.setText(cuedeck::u8s(u8"Em reprodução"), juce::dontSendNotification);
  nowPlayingHeader.setFont(juce::FontOptions(14.0f, juce::Font::bold));
  nowPlayingHeader.setColour(juce::Label::textColourId, text);
  nowPlayingHeader.setTooltip(cuedeck::u8s(u8"Vozes activas do motor — progresso ilustrativo, não pico de medidor calibrado"));
  addAndMakeVisible(nowPlayingHeader);
  addAndMakeVisible(nowPlaying);

  rebuildPageTabs(2, 0);
}

void PadsView::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);

  // Separador do painel direito
  const int sideW = juce::jlimit(200, 280, getWidth() / 3);
  g.setColour(tokens::border);
  g.drawLine((float) (getWidth() - sideW), 8.0f,
             (float) (getWidth() - sideW), (float) getHeight() - 8.0f, 1.0f);
}

void PadsView::resized()
{
  auto bounds = getLocalBounds().reduced(12, 10);
  const int sideW = juce::jlimit(200, 280, getWidth() / 3);
  auto side = bounds.removeFromRight(sideW);
  bounds.removeFromRight(10);

  nowPlayingHeader.setBounds(side.removeFromTop(24));
  side.removeFromTop(6);
  nowPlaying.setBounds(side);

  titleLabel.setBounds(bounds.removeFromTop(24));
  bounds.removeFromTop(6);

  auto tabRow = bounds.removeFromTop(30);
  padsHelpLabel.setBounds(tabRow.removeFromRight(juce::jmin(360, tabRow.getWidth() / 2)).reduced(0, 2));
  tabRow.removeFromRight(12);

  for (auto* tab : pageTabs)
  {
    tab->setBounds(tabRow.removeFromLeft(88).reduced(0, 2));
    tabRow.removeFromLeft(6);
  }

  bounds.removeFromTop(10);
  layoutPadGrid(bounds);
}

void PadsView::refresh(const std::vector<cuedeck::cues::PadDefinition>& nextPads,
                       int page,
                       int pageCount,
                       const std::vector<cuedeck::audio::VoiceSnapshot>& nextVoices,
                       int highlightedPadNumber)
{
  pagePads = nextPads;
  voices = nextVoices;
  currentPage = page;
  highlightedPad = highlightedPadNumber;

  rebuildPageTabs(juce::jmax(1, pageCount), currentPage);

  for (int i = 0; i < kPadCount; ++i)
  {
    if (i < (int) pagePads.size())
    {
      const auto& p = pagePads[(size_t) i];
      const auto* voice = findVoiceForPad("pad:" + juce::String(p.number));
      const bool playing = voice != nullptr && voice->playing;
      const float progress = voice != nullptr ? (float) voice->progress : 0.0f;
      pads[i].setPad(p, playing, progress, p.number == highlightedPad);
      pads[i].setVisible(true);
    }
    else
    {
      pads[i].setVisible(false);
    }
  }

  nowPlaying.setVoices(voices);
  resized();
  repaint();
}

void PadsView::refresh(const cuedeck::cues::PadBank& bank,
                       const std::vector<cuedeck::audio::VoiceSnapshot>& nextVoices,
                       int highlightedPadNumber)
{
  refresh(bank.padsForCurrentPage(),
          bank.currentPage(),
          bank.pageCount(),
          nextVoices,
          highlightedPadNumber);
}

void PadsView::rebuildPageTabs(int pageCount, int page)
{
  while (pageTabs.size() > pageCount)
    pageTabs.removeLast();

  while (pageTabs.size() < pageCount)
  {
    const int index = pageTabs.size();
    auto* tab = pageTabs.add(new juce::TextButton(cuedeck::u8s(u8"Página ") + juce::String(index + 1)));
    tab->setClickingTogglesState(true);
    tab->setRadioGroupId(0xC0DE01);
    tab->setColour(juce::TextButton::buttonColourId, tokens::surface);
    tab->setColour(juce::TextButton::buttonOnColourId, tokens::accent);
    tab->setColour(juce::TextButton::textColourOffId, tokens::textSecondary);
    tab->setColour(juce::TextButton::textColourOnId, tokens::background);
    tab->setTooltip(cuedeck::u8s(u8"Mudar página de pads"));
    tab->onClick = [this, index]
    {
      if (onPageChanged)
        onPageChanged(index);
    };
    addAndMakeVisible(tab);
  }

  for (int i = 0; i < pageTabs.size(); ++i)
  {
    pageTabs[i]->setButtonText(cuedeck::u8s(u8"Página ") + juce::String(i + 1));
    pageTabs[i]->setTooltip(cuedeck::u8s(u8"Página ") + juce::String(i + 1)
                             + cuedeck::u8s(u8" de pads"));
    pageTabs[i]->setToggleState(i == page, juce::dontSendNotification);
  }
}

void PadsView::layoutPadGrid(juce::Rectangle<int> area)
{
  const int gap = 10;
  const int cellW = (area.getWidth() - gap * (kCols - 1)) / kCols;
  const int cellH = (area.getHeight() - gap * (kRows - 1)) / kRows;

  for (int row = 0; row < kRows; ++row)
  {
    for (int col = 0; col < kCols; ++col)
    {
      const int idx = row * kCols + col;
      pads[idx].setBounds(area.getX() + col * (cellW + gap),
                          area.getY() + row * (cellH + gap),
                          cellW,
                          cellH);
    }
  }
}

const cuedeck::audio::VoiceSnapshot* PadsView::findVoiceForPad(const juce::String& name) const
{
  for (const auto& v : voices)
    if (v.playing && v.cueId == name)
      return &v;
  for (const auto& v : voices)
    if (v.cueId == name)
      return &v;
  return nullptr;
}

juce::String PadsView::formatDuration(double sec)
{
  sec = juce::jmax(0.0, sec);
  const int totalTenths = (int) std::llround(sec * 10.0);
  const int mins = totalTenths / 600;
  const int secs = (totalTenths / 10) % 60;
  const int tenths = totalTenths % 10;
  return juce::String::formatted("%02d:%02d.%d", mins, secs, tenths);
}
}

#include "TopBar.h"

#include "BrandData.h"
#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
namespace
{
constexpr int kBarHeight = 48;
}

juce::Font TopBar::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

TopBar::TopBar()
{
  using namespace tokens;

  brandLabel.setText("CueDeck", juce::dontSendNotification);
  brandLabel.setFont(segoe(18.0f, juce::Font::bold));
  brandLabel.setColour(juce::Label::textColourId, text);
  brandLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(brandLabel);

  projectLabel.setFont(segoe(13.0f));
  projectLabel.setColour(juce::Label::textColourId, text);
  projectLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(projectLabel);

  savedLabel.setFont(segoe(12.0f));
  savedLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(savedLabel);

  engineLabel.setFont(segoe(12.0f));
  engineLabel.setColour(juce::Label::textColourId, textSecondary);
  engineLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(engineLabel);

  conceptPill.setText("CONCEITO VISUAL", juce::dontSendNotification);
  conceptPill.setFont(segoe(11.0f, juce::Font::bold));
  conceptPill.setColour(juce::Label::textColourId, textSecondary);
  conceptPill.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(conceptPill);

  timecodeLabel.setFont(segoe(22.0f, juce::Font::bold));
  timecodeLabel.setColour(juce::Label::textColourId, text);
  timecodeLabel.setJustificationType(juce::Justification::centredRight);
  addAndMakeVisible(timecodeLabel);

  timecodeMetaLabel.setFont(segoe(11.0f));
  timecodeMetaLabel.setColour(juce::Label::textColourId, textSecondary);
  timecodeMetaLabel.setJustificationType(juce::Justification::centredRight);
  timecodeMetaLabel.setText("LTC · 25 fps · LOCK", juce::dontSendNotification);
  addAndMakeVisible(timecodeMetaLabel);

  setProjectName("Espetáculo 01");
  setSaved(true);
  setEngineInfo("48 kHz");
  setTimecode("00:00:00:00");

  setSize(1280, kBarHeight);
}

void TopBar::paint(juce::Graphics& g)
{
  using namespace tokens;

  g.fillAll(background);

  auto bounds = getLocalBounds().toFloat();

  {
    static const auto symbol = juce::ImageFileFormat::loadFrom(
      cuedeck_brand::CueDeck_Simbolo_256_png,
      cuedeck_brand::CueDeck_Simbolo_256_pngSize);
    if (symbol.isValid())
    {
      const float size = 28.0f;
      const float x = 12.0f;
      const float y = (bounds.getHeight() - size) * 0.5f;
      g.drawImageWithin(symbol,
                        (int) x, (int) y, (int) size, (int) size,
                        juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize,
                        false);
    }
  }

  // Indicador de estado Guardado.
  {
    const auto savedBounds = savedLabel.getBounds().toFloat();
    const float cx = savedBounds.getX() - 10.0f;
    const float cy = savedBounds.getCentreY();
    g.setColour(isSaved ? playing : warning);
    g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
  }

  // Meta LOCK — ponto verde.
  {
    const auto meta = timecodeMetaLabel.getBounds().toFloat();
    g.setColour(playing);
    g.fillEllipse(meta.getRight() + 4.0f, meta.getCentreY() - 3.0f, 6.0f, 6.0f);
  }

  // Pílula central (fundo arredondado).
  {
    auto pill = conceptPill.getBounds().toFloat();
    g.setColour(surface);
    g.fillRoundedRectangle(pill, 13.0f);
    g.setColour(border);
    g.drawRoundedRectangle(pill.reduced(0.5f), 13.0f, 1.0f);
  }

  g.setColour(border);
  g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));
}

void TopBar::resized()
{
  auto area = getLocalBounds().reduced(12, 6);

  // Marca (espaço para o símbolo).
  brandLabel.setBounds(area.removeFromLeft(128).withTrimmedLeft(36));
  area.removeFromLeft(16);

  // Projecto + estado.
  projectLabel.setBounds(area.removeFromLeft(160));
  area.removeFromLeft(8);
  savedLabel.setBounds(area.removeFromLeft(80).withTrimmedLeft(12));
  area.removeFromLeft(16);

  // Engine.
  engineLabel.setBounds(area.removeFromLeft(72));

  // Timecode à direita.
  auto right = area.removeFromRight(180);
  timecodeLabel.setBounds(right.removeFromTop(right.getHeight() / 2 + 4));
  timecodeMetaLabel.setBounds(right.withTrimmedRight(12));

  // Pílula central.
  const int pillW = 140;
  const int pillH = 26;
  conceptPill.setBounds((getWidth() - pillW) / 2, (getHeight() - pillH) / 2, pillW, pillH);
}

void TopBar::setProjectName(const juce::String& name)
{
  projectLabel.setText(name, juce::dontSendNotification);
}

void TopBar::setSaved(bool saved)
{
  isSaved = saved;
  using namespace tokens;
  savedLabel.setText(saved ? "Guardado" : "Por guardar", juce::dontSendNotification);
  savedLabel.setColour(juce::Label::textColourId, saved ? playing : warning);
  repaint();
}

void TopBar::setEngineInfo(const juce::String& info)
{
  engineLabel.setText(info, juce::dontSendNotification);
}

void TopBar::setTimecode(const juce::String& timecode)
{
  timecodeLabel.setText(timecode, juce::dontSendNotification);
}
}

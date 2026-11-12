#include "TransportBar.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
namespace
{
constexpr int kBarHeight = 72;
}

juce::Font TransportBar::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

void TransportBar::styleButton(juce::TextButton& button, juce::Colour fill, juce::Colour textColour)
{
  button.setColour(juce::TextButton::buttonColourId, fill);
  button.setColour(juce::TextButton::buttonOnColourId, fill.brighter(0.08f));
  button.setColour(juce::TextButton::textColourOffId, textColour);
  button.setColour(juce::TextButton::textColourOnId, textColour);
}

TransportBar::TransportBar()
{
  using namespace tokens;

  styleButton(goButton, playing, background);
  goButton.setButtonText("   GO");
  goButton.setTooltip(cuedeck::u8s(u8"GO — dispara a cue em standby; Space (sem modificadores)"));
  goButton.onClick = [this]
  {
    if (onGo)
      onGo();
  };
  addAndMakeVisible(goButton);

  nextCueCaption.setText(cuedeck::u8s(u8"PRÓXIMA CUE"), juce::dontSendNotification);
  nextCueCaption.setFont(segoe(11.0f, juce::Font::bold));
  nextCueCaption.setColour(juce::Label::textColourId, textSecondary);
  nextCueCaption.setJustificationType(juce::Justification::centredLeft);
  nextCueCaption.setTooltip(cuedeck::u8s(u8"Cue em standby — Ctrl+J na lista para saltar até ela"));
  addAndMakeVisible(nextCueCaption);

  nextCueLabel.setFont(segoe(18.0f, juce::Font::bold));
  nextCueLabel.setColour(juce::Label::textColourId, text);
  nextCueLabel.setJustificationType(juce::Justification::centredLeft);
  nextCueLabel.setTooltip(cuedeck::u8s(u8"Cue em standby (GO dispara esta)"));
  addAndMakeVisible(nextCueLabel);

  remainingLabel.setFont(segoe(13.0f));
  remainingLabel.setColour(juce::Label::textColourId, textSecondary);
  remainingLabel.setJustificationType(juce::Justification::centredLeft);
  remainingLabel.setTooltip(cuedeck::u8s(u8"Tempo restante / countdown Wait (amostras do motor → UI; AutoFollow continua no motor)"));
  addAndMakeVisible(remainingLabel);

  styleButton(pauseButton, surface, text);
  pauseButton.setTooltip(cuedeck::u8s(u8"Pausa todas as vozes activas — Ctrl+Space (não avança a standby)"));
  pauseButton.onClick = [this]
  {
    if (onPause)
      onPause();
  };
  addAndMakeVisible(pauseButton);

  styleButton(stopButton, surface, text);
  stopButton.setTooltip(cuedeck::u8s(u8"Stop — pára vozes/Wait; Ctrl+. (ponto). Não é PANIC."));
  stopButton.onClick = [this]
  {
    if (onStop)
      onStop();
  };
  addAndMakeVisible(stopButton);

  styleButton(panicButton, danger, text);
  panicButton.setTooltip(cuedeck::u8s(u8"PANIC — Escape; R para rearmar"));
  panicButton.onClick = [this]
  {
    if (onPanic)
      onPanic();
  };
  addAndMakeVisible(panicButton);

  setNextCueText(cuedeck::u8s(u8"—"));
  setSize(1280, kBarHeight);
}

void TransportBar::paint(juce::Graphics& g)
{
  using namespace tokens;

  g.fillAll(panel);

  g.setColour(border);
  g.drawHorizontalLine(0, 0.0f, static_cast<float>(getWidth()));
}

void TransportBar::paintOverChildren(juce::Graphics& g)
{
  using namespace tokens;

  // Triângulo play sobre o botão GO (após o TextButton pintar).
  const auto go = goButton.getBounds().toFloat();
  const float iconSize = 14.0f;
  const float iconX = go.getX() + 16.0f;
  const float iconY = go.getCentreY() - iconSize * 0.5f;
  juce::Path triangle;
  triangle.addTriangle(iconX, iconY,
                       iconX, iconY + iconSize,
                       iconX + iconSize * 0.85f, iconY + iconSize * 0.5f);
  g.setColour(background);
  g.fillPath(triangle);
}

void TransportBar::resized()
{
  auto area = getLocalBounds().reduced(12, 10);

  const int goW = 120;
  goButton.setBounds(area.removeFromLeft(goW));
  area.removeFromLeft(16);

  auto nextArea = area.removeFromLeft(juce::jmax(220, area.getWidth() / 3));
  nextCueCaption.setBounds(nextArea.removeFromTop(16));
  nextCueLabel.setBounds(nextArea.removeFromTop(24));
  remainingLabel.setBounds(nextArea);

  const int btnW = 132;
  const int panicW = 110;
  const int gap = 8;

  panicButton.setBounds(area.removeFromRight(panicW));
  area.removeFromRight(gap);
  stopButton.setBounds(area.removeFromRight(btnW));
  area.removeFromRight(gap);
  pauseButton.setBounds(area.removeFromRight(btnW));
}

void TransportBar::setNextCueText(const juce::String& text)
{
  nextCueLabel.setText(text, juce::dontSendNotification);
}

void TransportBar::setRemainingText(const juce::String& text)
{
  remainingLabel.setText(text, juce::dontSendNotification);
}
}

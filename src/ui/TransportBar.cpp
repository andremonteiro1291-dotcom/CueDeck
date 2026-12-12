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

juce::String TransportBar::formatClock(double sec)
{
  const int total = juce::jmax(0, (int) std::floor(sec + 0.5));
  const int m = total / 60;
  const int s = total % 60;
  return juce::String::formatted("%d:%02d", m, s);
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
  addAndMakeVisible(nextCueCaption);

  nextCueLabel.setFont(segoe(16.0f, juce::Font::bold));
  nextCueLabel.setColour(juce::Label::textColourId, text);
  nextCueLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(nextCueLabel);

  nowPlayingLabel.setFont(segoe(11.0f));
  nowPlayingLabel.setColour(juce::Label::textColourId, textSecondary);
  nowPlayingLabel.setJustificationType(juce::Justification::topLeft);
  nowPlayingLabel.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(nowPlayingLabel);

  styleButton(pauseButton, surface, text);
  pauseButton.setTooltip(cuedeck::u8s(u8"Pausa todas as vozes activas — Ctrl+Space"));
  pauseButton.onClick = [this]
  {
    if (onPause)
      onPause();
  };
  addAndMakeVisible(pauseButton);

  styleButton(stopButton, surface, text);
  stopButton.setTooltip(cuedeck::u8s(u8"Stop — pára vozes/Wait; Ctrl+."));
  stopButton.onClick = [this]
  {
    if (onStop)
      onStop();
  };
  addAndMakeVisible(stopButton);

  styleButton(correctButton, surface, text);
  correctButton.setButtonText(cuedeck::u8s(u8"Corrigir GO"));
  correctButton.setTooltip(cuedeck::u8s(u8"Corrigir último GO — pára essas vozes e re-arma a standby"));
  correctButton.onClick = [this]
  {
    if (onCorrectLastGo)
      onCorrectLastGo();
  };
  addAndMakeVisible(correctButton);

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

  const int goW = 110;
  goButton.setBounds(area.removeFromLeft(goW));
  area.removeFromLeft(12);

  auto nextArea = area.removeFromLeft(juce::jmax(240, area.getWidth() / 3));
  nextCueCaption.setBounds(nextArea.removeFromTop(14));
  nextCueLabel.setBounds(nextArea.removeFromTop(20));
  nowPlayingLabel.setBounds(nextArea);

  const int btnW = 118;
  const int correctW = 108;
  const int panicW = 100;
  const int gap = 6;

  panicButton.setBounds(area.removeFromRight(panicW));
  area.removeFromRight(gap);
  correctButton.setBounds(area.removeFromRight(correctW));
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
  nowPlayingLabel.setText(text, juce::dontSendNotification);
}

void TransportBar::setNowPlaying(const std::vector<cuedeck::audio::VoiceSnapshot>& voices)
{
  juce::StringArray lines;
  int shown = 0;
  for (const auto& v : voices)
  {
    if (! v.playing && ! v.paused)
      continue;
    if (shown >= 3)
      break;
    const double rem = juce::jmax(0.0, v.lengthSec - v.positionSec);
    lines.add(v.label + "  " + formatClock(v.positionSec) + " / −" + formatClock(rem));
    ++shown;
  }
  if (lines.isEmpty())
    nowPlayingLabel.setText(cuedeck::u8s(u8"Em reprodução: —"), juce::dontSendNotification);
  else
    nowPlayingLabel.setText(lines.joinIntoString("\n"), juce::dontSendNotification);
}
}

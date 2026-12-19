#include "TransportBar.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
namespace
{
constexpr int kBarHeight = 118;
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

TransportBar::VoiceRow::VoiceRow()
{
  using namespace tokens;
  nameLabel.setFont(TransportBar::segoe(12.0f, juce::Font::bold));
  nameLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(nameLabel);
  timeLabel.setFont(TransportBar::segoe(11.0f));
  timeLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(timeLabel);
  gainLabel.setFont(TransportBar::segoe(10.0f));
  gainLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(gainLabel);
  gainSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  gainSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  gainSlider.setRange(-24.0, 12.0, 0.5);
  addAndMakeVisible(gainSlider);
  pauseBtn.setColour(juce::TextButton::buttonColourId, surface);
  stopBtn.setColour(juce::TextButton::buttonColourId, surface);
  addAndMakeVisible(pauseBtn);
  addAndMakeVisible(stopBtn);
  setVisible(false);
}

void TransportBar::VoiceRow::resized()
{
  auto a = getLocalBounds().reduced(2, 1);
  stopBtn.setBounds(a.removeFromRight(28));
  a.removeFromRight(2);
  pauseBtn.setBounds(a.removeFromRight(28));
  a.removeFromRight(4);
  auto gainArea = a.removeFromRight(90);
  gainLabel.setBounds(gainArea.removeFromTop(12));
  gainSlider.setBounds(gainArea);
  nameLabel.setBounds(a.removeFromTop(14));
  timeLabel.setBounds(a);
}

void TransportBar::VoiceRow::paint(juce::Graphics& g)
{
  using namespace tokens;
  auto c = surface;
  if (warn == RemainingWarnLevel::Warn30)
    c = warning.withAlpha(0.25f);
  else if (warn == RemainingWarnLevel::Warn10)
    c = warning.withAlpha(0.45f);
  else if (warn == RemainingWarnLevel::Warn5)
    c = danger.withAlpha(0.45f);
  g.setColour(c);
  g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
}

void TransportBar::VoiceRow::apply(const cuedeck::audio::VoiceSnapshot& v,
                                   RemainingWarnLevel level,
                                   TransportBar& owner)
{
  updating = true;
  instanceId = v.instanceId;
  warn = level;
  setVisible(true);
  juce::String mark;
  if (level == RemainingWarnLevel::Warn5)
    mark = "! ";
  else if (level == RemainingWarnLevel::Warn10)
    mark = "* ";
  else if (level == RemainingWarnLevel::Warn30)
    mark = cuedeck::u8s(u8"· ");
  nameLabel.setText(mark + v.label, juce::dontSendNotification);
  const double rem = juce::jmax(0.0, v.lengthSec - v.positionSec);
  juce::String time = formatShowClock(v.positionSec) + " / " + formatRemainingClock(rem);
  if (v.fadingOut)
    time = cuedeck::u8s(u8"FADE ") + formatRemainingClock(rem);
  else if (v.loop)
    time += cuedeck::u8s(u8"  ∞");
  if (v.paused)
    time += cuedeck::u8s(u8"  PAUSA");
  timeLabel.setText(time, juce::dontSendNotification);
  gainLabel.setText(juce::String(v.gainDbTemp, 1) + " dB", juce::dontSendNotification);
  gainSlider.setValue(v.gainDbTemp, juce::dontSendNotification);
  pauseBtn.onClick = [&owner, id = v.instanceId]
  {
    if (owner.onPauseInstance)
      owner.onPauseInstance(id);
  };
  stopBtn.onClick = [&owner, id = v.instanceId]
  {
    if (owner.onStopInstance)
      owner.onStopInstance(id);
  };
  gainSlider.onValueChange = [this, &owner]
  {
    if (updating)
      return;
    gainLabel.setText(juce::String(gainSlider.getValue(), 1) + " dB", juce::dontSendNotification);
    if (owner.onInstanceGain)
      owner.onInstanceGain(instanceId, gainSlider.getValue());
  };
  updating = false;
  repaint();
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
  addAndMakeVisible(nextCueCaption);

  nextCueLabel.setFont(segoe(15.0f, juce::Font::bold));
  nextCueLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(nextCueLabel);

  autoFollowLabel.setFont(segoe(11.0f));
  autoFollowLabel.setColour(juce::Label::textColourId, accent);
  addAndMakeVisible(autoFollowLabel);

  overflowLabel.setFont(segoe(11.0f));
  overflowLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(overflowLabel);

  for (auto& r : rows)
    addAndMakeVisible(r);

  offscreenButton.setButtonText({});
  offscreenButton.setColour(juce::TextButton::buttonColourId, surface);
  offscreenButton.setColour(juce::TextButton::textColourOffId, warning);
  offscreenButton.setVisible(false);
  offscreenButton.onClick = [this]
  {
    if (onScrollToOffscreenCue)
      onScrollToOffscreenCue();
  };
  addAndMakeVisible(offscreenButton);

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
  correctButton.onClick = [this]
  {
    if (onCorrectLastGo)
      onCorrectLastGo();
  };
  addAndMakeVisible(correctButton);

  styleButton(panicButton, danger, text);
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
  auto area = getLocalBounds().reduced(12, 8);
  const int goW = 110;
  goButton.setBounds(area.removeFromLeft(goW).withHeight(52).withY(area.getY() + 8));
  area.removeFromLeft(12);

  auto nextArea = area.removeFromLeft(juce::jmax(220, area.getWidth() / 4));
  nextCueCaption.setBounds(nextArea.removeFromTop(14));
  nextCueLabel.setBounds(nextArea.removeFromTop(20));
  autoFollowLabel.setBounds(nextArea.removeFromTop(16));
  offscreenButton.setBounds(nextArea.removeFromTop(22));

  const int btnW = 118;
  const int correctW = 108;
  const int panicW = 100;
  const int gap = 6;
  auto btnCol = area.removeFromRight(btnW + panicW + correctW + gap * 3 + 20);
  panicButton.setBounds(btnCol.removeFromRight(panicW).withHeight(36).withY(area.getY() + 8));
  btnCol.removeFromRight(gap);
  correctButton.setBounds(btnCol.removeFromRight(correctW).withHeight(36).withY(area.getY() + 8));
  btnCol.removeFromRight(gap);
  stopButton.setBounds(btnCol.removeFromRight(btnW).withHeight(36).withY(area.getY() + 8));
  btnCol.removeFromRight(gap);
  pauseButton.setBounds(btnCol.removeFromRight(btnW).withHeight(36).withY(area.getY() + 8));

  overflowLabel.setBounds(area.removeFromBottom(14));
  const int rowH = juce::jmax(28, area.getHeight() / 3);
  for (auto& r : rows)
    r.setBounds(area.removeFromTop(rowH).reduced(0, 1));
}

void TransportBar::setNextCueText(const juce::String& text)
{
  nextCueLabel.setText(text, juce::dontSendNotification);
}

void TransportBar::setAutoFollowText(const juce::String& text)
{
  autoFollowLabel.setText(text, juce::dontSendNotification);
}

void TransportBar::setRemainingText(const juce::String&)
{
}

void TransportBar::setWarnThresholds(const ShowWarnThresholds& t)
{
  warnThresholds = t;
}

void TransportBar::setOffscreenHint(const juce::String& text, bool visible)
{
  offscreenButton.setButtonText(text);
  offscreenButton.setVisible(visible && text.isNotEmpty());
}

void TransportBar::setNowPlaying(const std::vector<cuedeck::audio::VoiceSnapshot>& voices)
{
  std::vector<const cuedeck::audio::VoiceSnapshot*> active;
  for (const auto& v : voices)
    if (v.playing || v.paused)
      active.push_back(&v);

  for (int i = 0; i < 3; ++i)
  {
    if (i < (int) active.size())
    {
      const auto& v = *active[(size_t) i];
      const double rem = juce::jmax(0.0, v.lengthSec - v.positionSec);
      const auto level = remainingWarnLevel(rem, v.lengthSec, warnThresholds);
      rows[i].apply(v, level, *this);
    }
    else
    {
      rows[i].setVisible(false);
      rows[i].instanceId.clear();
    }
  }

  const int extra = juce::jmax(0, (int) active.size() - 3);
  overflowLabel.setText(extra > 0 ? ("+" + juce::String(extra) + cuedeck::u8s(u8" vozes"))
                                  : juce::String(),
                        juce::dontSendNotification);
}
}

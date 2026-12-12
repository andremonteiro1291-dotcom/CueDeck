#include "TopBar.h"
#include "app/Utf8.h"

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
  brandLabel.setTooltip(cuedeck::u8s(u8"CueDeck — software de ensaio; sem certificação de hardware neste marco"));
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

  lockLabel.setFont(segoe(11.0f, juce::Font::bold));
  lockLabel.setColour(juce::Label::textColourId, warning);
  lockLabel.setJustificationType(juce::Justification::centredLeft);
  lockLabel.setText(cuedeck::u8s(u8"BLOQUEADO"), juce::dontSendNotification);
  lockLabel.setVisible(false);
  addAndMakeVisible(lockLabel);

  stopwatchLabel.setFont(segoe(14.0f, juce::Font::bold));
  stopwatchLabel.setColour(juce::Label::textColourId, text);
  stopwatchLabel.setJustificationType(juce::Justification::centred);
  stopwatchLabel.setVisible(false);
  addAndMakeVisible(stopwatchLabel);

  stopwatchPauseBtn.setButtonText(cuedeck::u8s(u8"⏸"));
  stopwatchPauseBtn.setTooltip(cuedeck::u8s(u8"Pausar / retomar cronómetro"));
  stopwatchPauseBtn.setVisible(false);
  stopwatchPauseBtn.onClick = [this]
  {
    if (onStopwatchPauseToggle)
      onStopwatchPauseToggle();
  };
  addAndMakeVisible(stopwatchPauseBtn);

  stopwatchResetBtn.setButtonText(cuedeck::u8s(u8"↺"));
  stopwatchResetBtn.setTooltip(cuedeck::u8s(u8"Repor cronómetro"));
  stopwatchResetBtn.setVisible(false);
  stopwatchResetBtn.onClick = [this]
  {
    if (onStopwatchReset)
      onStopwatchReset();
  };
  addAndMakeVisible(stopwatchResetBtn);

  audioCpuLabel.setFont(segoe(11.0f));
  audioCpuLabel.setColour(juce::Label::textColourId, textSecondary);
  audioCpuLabel.setJustificationType(juce::Justification::centredLeft);
  audioCpuLabel.setTooltip(cuedeck::u8s(u8"Misses do lock de áudio (callback sem wait)"));
  addAndMakeVisible(audioCpuLabel);

  conceptPill.setVisible(false);

  auto setupMode = [this](juce::TextButton& button, const juce::String& label, int mode)
  {
    button.setButtonText(label);
    button.setWantsKeyboardFocus(false);
    button.setMouseClickGrabsKeyboardFocus(false);
    button.setClickingTogglesState(true);
    button.setRadioGroupId(2401);
    button.onClick = [this, mode] { applyMode(mode, true); };
    addAndMakeVisible(button);
  };
  setupMode(ensaioButton, "Ensaio", 0);
  setupMode(espetaculoButton, cuedeck::u8s(u8"Espetáculo"), 1);
  ensaioButton.setTooltip(cuedeck::u8s(
      u8"Ensaio — programar e testar o projecto"));
  espetaculoButton.setTooltip(cuedeck::u8s(
      u8"Espetáculo — estrutura bloqueada; operação ao vivo"));
  applyMode(0, false);

  timecodeLabel.setFont(segoe(22.0f, juce::Font::bold));
  timecodeLabel.setColour(juce::Label::textColourId, text);
  timecodeLabel.setJustificationType(juce::Justification::centredRight);
  addAndMakeVisible(timecodeLabel);

  timecodeMetaLabel.setFont(segoe(11.0f));
  timecodeMetaLabel.setColour(juce::Label::textColourId, textSecondary);
  timecodeMetaLabel.setJustificationType(juce::Justification::centredRight);
  addAndMakeVisible(timecodeMetaLabel);

  setProjectName(cuedeck::u8s(u8"Espetáculo 01"));
  setSaved(true);
  setEngineInfo("48 kHz");
  setTimecode("00:00:00:00");
  setTimecodeMeta(25, false);
  setAudioCpuHint({});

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

  {
    const auto savedBounds = savedLabel.getBounds().toFloat();
    const float cx = savedBounds.getX() - 10.0f;
    const float cy = savedBounds.getCentreY();
    g.setColour(isSaved ? playing : warning);
    g.fillEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f);
  }

  if (showLocked)
  {
    g.setColour(warning.withAlpha(0.15f));
    g.fillRect(lockLabel.getBounds().expanded(4, 2));
  }

  if (timecodeLocked)
  {
    const auto meta = timecodeMetaLabel.getBounds().toFloat();
    g.setColour(playing);
    g.fillEllipse(meta.getRight() + 4.0f, meta.getCentreY() - 3.0f, 6.0f, 6.0f);
  }

  g.setColour(border);
  g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));
}

void TopBar::resized()
{
  auto area = getLocalBounds().reduced(12, 6);

  brandLabel.setBounds(area.removeFromLeft(110).withTrimmedLeft(36));
  area.removeFromLeft(10);

  projectLabel.setBounds(area.removeFromLeft(140));
  area.removeFromLeft(6);
  savedLabel.setBounds(area.removeFromLeft(72).withTrimmedLeft(12));
  area.removeFromLeft(8);

  engineLabel.setBounds(area.removeFromLeft(64));
  area.removeFromLeft(6);
  audioCpuLabel.setBounds(area.removeFromLeft(88));
  area.removeFromLeft(6);
  lockLabel.setBounds(area.removeFromLeft(showLocked ? 78 : 0));

  if (stopwatchLabel.isVisible())
  {
    area.removeFromLeft(6);
    stopwatchLabel.setBounds(area.removeFromLeft(72));
    stopwatchPauseBtn.setBounds(area.removeFromLeft(28));
    stopwatchResetBtn.setBounds(area.removeFromLeft(28));
  }

  auto right = area.removeFromRight(0);
  timecodeLabel.setBounds(right.removeFromTop(right.getHeight() / 2 + 4));
  timecodeMetaLabel.setBounds(right.withTrimmedRight(12));
  area.removeFromRight(12);

  const int gap = 4;
  int buttonW = 110;
  if (area.getWidth() < buttonW * 2 + gap)
    buttonW = juce::jmax(72, (area.getWidth() - gap) / 2);
  const int used = buttonW * 2 + gap;
  auto modes = area.withSizeKeepingCentre(juce::jmin(used, area.getWidth()), area.getHeight());
  ensaioButton.setBounds(modes.removeFromLeft(buttonW));
  modes.removeFromLeft(juce::jmin(gap, modes.getWidth()));
  espetaculoButton.setBounds(modes);
}

void TopBar::styleModeButton(juce::TextButton& button)
{
  using namespace tokens;
  const bool on = button.getToggleState();
  button.setColour(juce::TextButton::buttonColourId, on ? accent : surface);
  button.setColour(juce::TextButton::buttonOnColourId, accent);
  button.setColour(juce::TextButton::textColourOffId, on ? background : text);
  button.setColour(juce::TextButton::textColourOnId, background);
}

void TopBar::applyMode(int mode, bool notify)
{
  mode = juce::jlimit(0, 1, mode);
  const bool changed = mode != selectedMode;
  selectedMode = mode;

  juce::TextButton* buttons[] = { &ensaioButton, &espetaculoButton };
  for (int i = 0; i < 2; ++i)
  {
    buttons[i]->setToggleState(i == mode, juce::dontSendNotification);
    styleModeButton(*buttons[i]);
  }

  if (notify && changed && onModeChanged)
    onModeChanged(mode);
}

void TopBar::setMode(int mode)
{
  applyMode(mode, false);
}

void TopBar::setProjectName(const juce::String& name)
{
  projectLabel.setText(name, juce::dontSendNotification);
}

void TopBar::setSaved(bool saved)
{
  isSaved = saved;
  using namespace tokens;
  savedLabel.setText(saved ? cuedeck::u8s(u8"Guardado") : cuedeck::u8s(u8"Por guardar"),
                     juce::dontSendNotification);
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

void TopBar::setTimecodeMeta(int frameRate, bool locked)
{
  juce::ignoreUnused(frameRate, locked);
  timecodeLocked = false;
  timecodeLabel.setText("LTC / MTC", juce::dontSendNotification);
  timecodeLabel.setTooltip(cuedeck::u8s(u8"Desativados a pedido do operador"));
  timecodeMetaLabel.setText("Desativados", juce::dontSendNotification);
  timecodeLabel.setVisible(false);
  timecodeMetaLabel.setVisible(false);
}

void TopBar::setShowStopwatch(const juce::String& hhmmss, bool visible)
{
  stopwatchLabel.setVisible(visible);
  stopwatchPauseBtn.setVisible(visible);
  stopwatchResetBtn.setVisible(visible);
  if (visible)
    stopwatchLabel.setText(hhmmss, juce::dontSendNotification);
  resized();
}

void TopBar::setShowLock(bool locked)
{
  showLocked = locked;
  lockLabel.setVisible(locked);
  resized();
  repaint();
}

void TopBar::setAudioCpuHint(const juce::String& hint)
{
  if (hint.isEmpty())
    audioCpuLabel.setText(cuedeck::u8s(u8"CPU/áudio"), juce::dontSendNotification);
  else
    audioCpuLabel.setText(cuedeck::u8s(u8"CPU/áudio ") + hint, juce::dontSendNotification);
}
}

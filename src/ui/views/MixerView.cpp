#include "ui/views/MixerView.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
namespace
{
constexpr float kMeterFloorDb = -60.0f;
}

juce::Font MixerView::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

MixerView::MixerView()
{
  using namespace tokens;

  titleLabel.setText(cuedeck::u8s(u8"Mixer — Saídas principais"), juce::dontSendNotification);
  titleLabel.setFont(segoe(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  titleLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(titleLabel);

  clockNote.setText(cuedeck::u8s(u8"Dois relógios independentes não estão sincronizados à amostra."),
                    juce::dontSendNotification);
  clockNote.setFont(segoe(11.0f));
  clockNote.setColour(juce::Label::textColourId, textSecondary);
  clockNote.setJustificationType(juce::Justification::centredLeft);
  clockNote.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(clockNote);

  pluginNote.setText(cuedeck::u8s(u8"Plugins em processo — um crash pode derrubar o áudio."),
                     juce::dontSendNotification);
  pluginNote.setFont(segoe(11.0f));
  pluginNote.setColour(juce::Label::textColourId, warning);
  pluginNote.setJustificationType(juce::Justification::centredLeft);
  pluginNote.setMinimumHorizontalScale(0.65f);
  addAndMakeVisible(pluginNote);

  liveShowNote.setText(cuedeck::u8s(u8"Espetáculo: faders/mute/solo ao vivo; sync ao sair do modo."),
                       juce::dontSendNotification);
  liveShowNote.setFont(segoe(11.0f));
  liveShowNote.setColour(juce::Label::textColourId, accent);
  liveShowNote.setJustificationType(juce::Justification::centredLeft);
  liveShowNote.setMinimumHorizontalScale(0.65f);
  liveShowNote.setVisible(false);
  addChildComponent(liveShowNote);
}

void MixerView::setLiveShowHint(bool liveShow)
{
  liveShowNote.setVisible(liveShow);
  resized();
}

void MixerView::paint(juce::Graphics& g)
{
  using namespace tokens;
  g.fillAll(background);
  g.setColour(panel);
  g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f);
  g.setColour(border);
  g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f, 1.0f);
}

void MixerView::resized()
{
  auto area = getLocalBounds().reduced(12);
  titleLabel.setBounds(area.removeFromTop(20));
  clockNote.setBounds(area.removeFromTop(16));
  pluginNote.setBounds(area.removeFromTop(16));
  if (liveShowNote.isVisible())
    liveShowNote.setBounds(area.removeFromTop(16));
  area.removeFromTop(4);

  if (strips.isEmpty())
    return;

  const int stripW = juce::jmax(96, area.getWidth() / strips.size());
  for (auto* strip : strips)
    strip->setBounds(area.removeFromLeft(stripW).reduced(4, 0));
}

void MixerView::refresh(const std::vector<cuedeck::persistence::BusDefinition>& buses,
                        const std::vector<cuedeck::audio::BusMeter>& meters)
{
  const bool countChanged = strips.size() != (int) buses.size();
  while (strips.size() > (int) buses.size())
    strips.removeLast();

  while (strips.size() < (int) buses.size())
  {
    auto* strip = strips.add(new ChannelStrip(*this));
    addAndMakeVisible(strip);
  }

  for (int i = 0; i < strips.size(); ++i)
  {
    const auto& bus = buses[(size_t) i];
    float peakL = 0.0f;
    float peakR = 0.0f;
    for (const auto& m : meters)
    {
      if (m.busId == bus.id)
      {
        peakL = m.peakL;
        peakR = m.peakR;
        break;
      }
    }
    strips[i]->apply(bus, peakL, peakR);
  }

  if (countChanged)
    resized();
  repaint();
}

//==============================================================================
MixerView::ChannelStrip::ChannelStrip(MixerView& ownerIn)
  : owner(ownerIn)
{
  using namespace tokens;

  nameLabel.setFont(MixerView::segoe(13.0f, juce::Font::bold));
  nameLabel.setColour(juce::Label::textColourId, text);
  nameLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(nameLabel);

  vstBadge.setText("VST3", juce::dontSendNotification);
  vstBadge.setFont(MixerView::segoe(10.0f, juce::Font::bold));
  vstBadge.setColour(juce::Label::textColourId, textSecondary);
  vstBadge.setColour(juce::Label::backgroundColourId, surface);
  vstBadge.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(vstBadge);

  deviceLabel.setFont(MixerView::segoe(11.0f));
  deviceLabel.setColour(juce::Label::textColourId, textSecondary);
  deviceLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(deviceLabel);

  gainLabel.setFont(MixerView::segoe(11.0f));
  gainLabel.setColour(juce::Label::textColourId, textSecondary);
  gainLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(gainLabel);

  fader.setSliderStyle(juce::Slider::LinearVertical);
  fader.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
  fader.setRange(-60.0, 12.0, 0.1);
  fader.setColour(juce::Slider::thumbColourId, text);
  fader.setColour(juce::Slider::trackColourId, border);
  fader.setColour(juce::Slider::backgroundColourId, surface);
  fader.onValueChange = [this]
  {
    if (updating)
      return;
    const double db = fader.getValue();
    gainLabel.setText(juce::String(db, 1) + " dB", juce::dontSendNotification);
    if (owner.onGain)
      owner.onGain(busId, db);
  };
  addAndMakeVisible(fader);

  muteButton.setConnectedEdges(juce::Button::ConnectedOnBottom);
  soloButton.setConnectedEdges(juce::Button::ConnectedOnTop);
  muteButton.setClickingTogglesState(true);
  soloButton.setClickingTogglesState(true);
  addAndMakeVisible(muteButton);
  addAndMakeVisible(soloButton);

  muteButton.onClick = [this]
  {
    muted = muteButton.getToggleState();
    styleToggle(muteButton, muted, tokens::danger);
    if (owner.onMute)
      owner.onMute(busId, muted);
    repaint();
  };

  soloButton.onClick = [this]
  {
    solo = soloButton.getToggleState();
    styleToggle(soloButton, solo, tokens::warning);
    if (owner.onSolo)
      owner.onSolo(busId, solo);
    repaint();
  };

  styleToggle(muteButton, false, tokens::danger);
  styleToggle(soloButton, false, tokens::warning);
}

void MixerView::ChannelStrip::styleToggle(juce::TextButton& button, bool active, juce::Colour activeColour)
{
  using namespace tokens;
  button.setColour(juce::TextButton::buttonColourId, active ? activeColour : surface);
  button.setColour(juce::TextButton::buttonOnColourId, activeColour);
  button.setColour(juce::TextButton::textColourOffId, active ? background : textSecondary);
  button.setColour(juce::TextButton::textColourOnId, background);
}

float MixerView::ChannelStrip::linearToMeterNorm(float peakLinear)
{
  if (peakLinear <= 1.0e-6f)
    return 0.0f;
  const float db = juce::Decibels::gainToDecibels(peakLinear, kMeterFloorDb);
  return juce::jlimit(0.0f, 1.0f, (db - kMeterFloorDb) / -kMeterFloorDb);
}

void MixerView::ChannelStrip::apply(const cuedeck::persistence::BusDefinition& bus,
                                    float peakLLinear,
                                    float peakRLinear)
{
  updating = true;
  busId = bus.id;
  accent = tokens::fromHex(bus.accentHex);
  nameLabel.setText(bus.name, juce::dontSendNotification);
  deviceLabel.setText(cuedeck::u8s(u8"Saída: ") + bus.deviceLabel, juce::dontSendNotification);
  if (! fader.isMouseButtonDown())
  {
    fader.setValue(bus.gainDb, juce::dontSendNotification);
    gainLabel.setText(juce::String(bus.gainDb, 1) + " dB", juce::dontSendNotification);
  }

  muted = bus.muted;
  solo = bus.solo;
  muteButton.setToggleState(muted, juce::dontSendNotification);
  soloButton.setToggleState(solo, juce::dontSendNotification);
  styleToggle(muteButton, muted, tokens::danger);
  styleToggle(soloButton, solo, tokens::warning);

  peakL = peakLLinear;
  peakR = peakRLinear;
  updating = false;
  repaint();
}

void MixerView::ChannelStrip::paint(juce::Graphics& g)
{
  using namespace tokens;

  auto bounds = getLocalBounds().toFloat();
  g.setColour(surface);
  g.fillRoundedRectangle(bounds, 8.0f);
  g.setColour(border);
  g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

  // Barra de acento no topo do strip.
  auto accentBar = bounds.removeFromTop(3.0f).reduced(6.0f, 0.0f);
  g.setColour(accent);
  g.fillRoundedRectangle(accentBar, 1.5f);

  // Medidores de pico (stereo) à esquerda do fader.
  auto meterArea = juce::Rectangle<float>((float) fader.getX() - 22.0f,
                                          (float) fader.getY(),
                                          16.0f,
                                          (float) fader.getHeight());
  if (meterArea.getHeight() > 8.0f)
  {
    auto left = meterArea.removeFromLeft(7.0f);
    meterArea.removeFromLeft(2.0f);
    auto right = meterArea.removeFromLeft(7.0f);

    auto paintMeter = [&](juce::Rectangle<float> slot, float peak)
    {
      g.setColour(background);
      g.fillRoundedRectangle(slot, 2.0f);
      const float n = linearToMeterNorm(peak);
      auto fill = slot.removeFromBottom(slot.getHeight() * n);
      g.setGradientFill(juce::ColourGradient(playing, fill.getBottomLeft(),
                                             warning, fill.getTopLeft(), false));
      g.fillRoundedRectangle(fill, 2.0f);
    };

    paintMeter(left, peakL);
    paintMeter(right, peakR);
  }
}

void MixerView::ChannelStrip::resized()
{
  auto area = getLocalBounds().reduced(8);
  area.removeFromTop(6);

  auto header = area.removeFromTop(22);
  vstBadge.setBounds(header.removeFromRight(42).reduced(0, 2));
  header.removeFromRight(4);
  nameLabel.setBounds(header);

  deviceLabel.setBounds(area.removeFromTop(18));
  area.removeFromTop(4);

  auto toggles = area.removeFromRight(28);
  muteButton.setBounds(toggles.removeFromTop(28));
  toggles.removeFromTop(6);
  soloButton.setBounds(toggles.removeFromTop(28));

  gainLabel.setBounds(area.removeFromBottom(20));
  area.removeFromBottom(4);

  // Espaço para medidores à esquerda do fader.
  area.removeFromLeft(24);
  fader.setBounds(area.reduced(4, 0));
}
}

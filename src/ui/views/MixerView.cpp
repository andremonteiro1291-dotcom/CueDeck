#include "ui/views/MixerView.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"
#include "ui/UiRefreshGuard.h"

namespace cuedeck::ui
{
namespace
{
constexpr float kMeterFloorDb = -60.0f;
constexpr int kFxPanelPreferredHeight = 280;
constexpr int kStripMinHeight = 120;
}

juce::Font MixerView::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

MixerView::FxFloatWindow::FxFloatWindow(MixerView& ownerIn)
  : DocumentWindow(cuedeck::u8s(u8"CueDeck — Configuração VST3"),
                   juce::Colours::darkgrey,
                   juce::DocumentWindow::closeButton),
    owner(ownerIn)
{
  setUsingNativeTitleBar(true);
  setResizable(true, false);
  setAlwaysOnTop(false);
}

void MixerView::FxFloatWindow::closeButtonPressed()
{
  owner.dockFxPanel();
}

MixerView::MixerView()
  : fxPanel(pluginCatalog)
{
  using namespace tokens;

  titleLabel.setText(cuedeck::u8s(u8"Mixer — gains e inserts VST3"), juce::dontSendNotification);
  titleLabel.setFont(segoe(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  titleLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(titleLabel);

  clockNote.setText(cuedeck::u8s(u8"Dois relógios independentes não estão sincronizados à amostra."),
                    juce::dontSendNotification);
  clockNote.setTooltip(cuedeck::u8s(
      u8"Sem ASRC entre duas placas — fase/amostra não garantidas neste marco."));
  clockNote.setFont(segoe(11.0f));
  clockNote.setColour(juce::Label::textColourId, textSecondary);
  clockNote.setJustificationType(juce::Justification::centredLeft);
  clockNote.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(clockNote);

  liveShowNote.setText(cuedeck::u8s(u8"Espetáculo: faders/mute/solo ao vivo; sync ao sair do modo."),
                       juce::dontSendNotification);
  liveShowNote.setTooltip(cuedeck::u8s(
      u8"Em Espetáculo o motor muda ao vivo; o JSON só sincroniza ao sair do modo."));
  liveShowNote.setFont(segoe(11.0f));
  liveShowNote.setColour(juce::Label::textColourId, accent);
  liveShowNote.setJustificationType(juce::Justification::centredLeft);
  liveShowNote.setMinimumHorizontalScale(0.65f);
  liveShowNote.setVisible(false);
  addChildComponent(liveShowNote);

  fxDockPlaceholder.setText(cuedeck::u8s(u8"Configuração VST3 destacada (único sítio de inserts)."),
                            juce::dontSendNotification);
  fxDockPlaceholder.setFont(segoe(12.0f));
  fxDockPlaceholder.setColour(juce::Label::textColourId, textSecondary);
  fxDockPlaceholder.setJustificationType(juce::Justification::centredLeft);
  fxDockPlaceholder.setVisible(false);
  addChildComponent(fxDockPlaceholder);

  fxDockButton.setButtonText(cuedeck::u8s(u8"Acoplar configuração VST3"));
  fxDockButton.setTooltip(cuedeck::u8s(u8"Voltar a colocar o painel VST3 dentro do Mixer"));
  fxDockButton.onClick = [this] { dockFxPanel(); };
  fxDockButton.setVisible(false);
  addChildComponent(fxDockButton);

  addAndMakeVisible(fxPanel);
  wireFxPanelCallbacks();
}

MixerView::~MixerView()
{
  if (fxFloatWindow != nullptr)
  {
    fxFloatWindow->clearContentComponent();
    fxFloatWindow.reset();
  }
}

void MixerView::wireFxPanelCallbacks()
{
  fxPanel.onAddEffect = [this](const juce::String& busId, const juce::String& path, const juce::String& name)
  {
    if (onAddEffect)
      onAddEffect(busId, path, name);
  };
  fxPanel.onRemoveEffect = [this](const juce::String& busId, int index)
  {
    if (onRemoveEffect)
      onRemoveEffect(busId, index);
  };
  fxPanel.onOpenEffect = [this](const juce::String& busId, int index)
  {
    if (onOpenEffect)
      onOpenEffect(busId, index);
  };
  fxPanel.onBypassEffect = [this](const juce::String& busId, int index, bool enabled)
  {
    if (onBypassEffect)
      onBypassEffect(busId, index, enabled);
  };
  fxPanel.onMoveEffect = [this](const juce::String& busId, int index, int delta)
  {
    if (onMoveEffect)
      onMoveEffect(busId, index, delta);
  };
  fxPanel.onToggleFloat = [this] { toggleFxFloat(); };
}

void MixerView::setLiveShowHint(bool liveShow)
{
  liveShowNote.setVisible(liveShow);
  resized();
}

void MixerView::setEffectsLocked(bool locked)
{
  effectsLocked = locked;
  fxPanel.setEffectsLocked(locked);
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
  if (liveShowNote.isVisible())
    liveShowNote.setBounds(area.removeFromTop(16));
  area.removeFromTop(4);

  const int fxBudget = juce::jmax(0, area.getHeight() - kStripMinHeight - 6);
  const int fxHeight = fxFloating ? juce::jmin(48, fxBudget)
                                  : juce::jmin(kFxPanelPreferredHeight, fxBudget);
  auto fxArea = area.removeFromBottom(fxHeight);
  if (fxHeight > 0)
    area.removeFromBottom(6);

  if (fxFloating)
  {
    // Não chamar setBounds no fxPanel aqui: pertence à janela flutuante.
    // setBounds({}) colapsava a janela destacada e deixava-a inutilizável.
    fxDockPlaceholder.setVisible(true);
    fxDockButton.setVisible(true);
    auto dockRow = fxArea;
    fxDockButton.setBounds(dockRow.removeFromRight(160).reduced(2));
    fxDockPlaceholder.setBounds(dockRow.reduced(4, 0));
  }
  else
  {
    fxDockPlaceholder.setVisible(false);
    fxDockPlaceholder.setBounds({});
    fxDockButton.setVisible(false);
    fxDockButton.setBounds({});
    if (fxPanel.getParentComponent() == this)
      fxPanel.setBounds(fxArea);
  }

  if (strips.isEmpty())
    return;

  const int stripW = juce::jmax(96, area.getWidth() / juce::jmax(1, strips.size()));
  for (auto* strip : strips)
    strip->setBounds(area.removeFromLeft(stripW).reduced(4, 0));
}

void MixerView::refresh(const std::vector<cuedeck::persistence::BusDefinition>& buses,
                        const std::vector<cuedeck::audio::BusMeter>& meters)
{
  outputBuses = buses;

  const bool countChanged = strips.size() != (int) buses.size();
  while (strips.size() > (int) buses.size())
    strips.removeLast();

  while (strips.size() < (int) buses.size())
  {
    auto* strip = strips.add(new ChannelStrip(*this));
    addAndMakeVisible(strip);
  }

  bool selectionStillValid = false;
  for (int i = 0; i < strips.size(); ++i)
  {
    const auto& bus = buses[(size_t) i];
    cuedeck::audio::BusMeter meter;
    meter.busId = bus.id;
    for (const auto& m : meters)
    {
      if (m.busId == bus.id)
      {
        meter = m;
        break;
      }
    }
    strips[i]->apply(bus, meter);
    const bool isSelected = bus.id == selectedBusId;
    strips[i]->setSelected(isSelected);
    if (isSelected)
      selectionStillValid = true;
  }

  if (! selectionStillValid)
  {
    if (! buses.empty())
      selectBus(buses.front().id);
    else
    {
      selectedBusId.clear();
      refreshFxPanel();
    }
  }
  else
  {
    refreshFxPanel();
  }

  if (countChanged)
    resized();
  repaint();
}

void MixerView::selectBus(const juce::String& busId)
{
  selectedBusId = busId;
  for (auto* strip : strips)
    strip->setSelected(strip->busId == selectedBusId);
  refreshFxPanel();
  repaint();
}

void MixerView::refreshFxPanel()
{
  const int index = selectedBusIndex();
  if (juce::isPositiveAndBelow(index, (int) outputBuses.size()))
    fxPanel.setBus(&outputBuses[(size_t) index]);
  else
    fxPanel.setBus(nullptr);
}

int MixerView::selectedBusIndex() const
{
  for (int i = 0; i < (int) outputBuses.size(); ++i)
    if (outputBuses[(size_t) i].id == selectedBusId)
      return i;
  return -1;
}

void MixerView::toggleFxFloat()
{
  if (fxFloating)
    dockFxPanel();
  else
    floatFxPanel();
}

void MixerView::floatFxPanel()
{
  if (fxFloating)
    return;
  fxFloating = true;
  fxPanel.setFloating(true);
  if (fxFloatWindow == nullptr)
    fxFloatWindow = std::make_unique<FxFloatWindow>(*this);

  removeChildComponent(&fxPanel);
  // false = a DocumentWindow gere o tamanho do conteúdo ao redimensionar.
  fxFloatWindow->setContentNonOwned(&fxPanel, false);
  fxFloatWindow->setVisible(true);
  if (fxFloatWindow->getWidth() < 200 || fxFloatWindow->getHeight() < 200)
    fxFloatWindow->centreWithSize(760, 520);
  fxPanel.setVisible(true);
  fxFloatWindow->toFront(true);
  resized();
}

void MixerView::dockFxPanel()
{
  if (! fxFloating)
    return;
  fxFloating = false;
  fxPanel.setFloating(false);
  if (fxFloatWindow != nullptr)
  {
    // Remover conteúdo sem destruir o painel (non-owned).
    fxFloatWindow->clearContentComponent();
    fxFloatWindow->setVisible(false);
  }
  addAndMakeVisible(fxPanel);
  fxPanel.setVisible(true);
  resized();
}

void MixerView::restoreFxPanelLayout()
{
  dockFxPanel();
}

//==============================================================================
MixerView::ChannelStrip::ChannelStrip(MixerView& ownerIn)
  : owner(ownerIn)
{
  using namespace tokens;

  nameLabel.setFont(MixerView::segoe(13.0f, juce::Font::bold));
  nameLabel.setColour(juce::Label::textColourId, text);
  nameLabel.setJustificationType(juce::Justification::centredLeft);
  nameLabel.setInterceptsMouseClicks(false, false);
  addAndMakeVisible(nameLabel);

  deviceLabel.setFont(MixerView::segoe(11.0f));
  deviceLabel.setColour(juce::Label::textColourId, textSecondary);
  deviceLabel.setJustificationType(juce::Justification::centredLeft);
  deviceLabel.setInterceptsMouseClicks(false, false);
  addAndMakeVisible(deviceLabel);

  fxCountLabel.setFont(MixerView::segoe(11.0f));
  fxCountLabel.setColour(juce::Label::textColourId, textSecondary);
  fxCountLabel.setJustificationType(juce::Justification::centredLeft);
  fxCountLabel.setInterceptsMouseClicks(false, false);
  addAndMakeVisible(fxCountLabel);

  loudnessLabel.setFont(MixerView::segoe(10.0f));
  loudnessLabel.setColour(juce::Label::textColourId, textSecondary);
  loudnessLabel.setJustificationType(juce::Justification::centredLeft);
  loudnessLabel.setInterceptsMouseClicks(false, false);
  addAndMakeVisible(loudnessLabel);

  gainLabel.setFont(MixerView::segoe(11.0f));
  gainLabel.setColour(juce::Label::textColourId, textSecondary);
  gainLabel.setJustificationType(juce::Justification::centred);
  gainLabel.setInterceptsMouseClicks(false, false);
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

  fxButton.setButtonText("FX");
  fxButton.setTooltip(cuedeck::u8s(u8"Seleccionar este master para a configuração VST3 (painel abaixo)"));
  fxButton.onClick = [this]
  {
    owner.selectBus(busId);
    if (! owner.fxFloating)
      owner.floatFxPanel();
  };
  addAndMakeVisible(fxButton);

  limiterToggle.setClickingTogglesState(true);
  limiterToggle.setTooltip(cuedeck::u8s(u8"Limitador de master (teto −1 dBTP pós-fader)"));
  limiterToggle.onClick = [this]
  {
    if (updating)
      return;
    if (owner.onLimiterChanged)
      owner.onLimiterChanged(busId, limiterToggle.getToggleState(), -1.0);
  };
  addAndMakeVisible(limiterToggle);

  resetLufsButton.setTooltip(cuedeck::u8s(u8"Repor LUFS integrado e máximos deste master"));
  resetLufsButton.onClick = [this]
  {
    if (owner.onResetLoudness)
      owner.onResetLoudness(busId);
  };
  addAndMakeVisible(resetLufsButton);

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

  fader.setTooltip(cuedeck::u8s(
    u8"Ganho do bus no PA (−60 … +12 dB). Em Espetáculo altera ao vivo sem marcar o projecto sujo."));
  muteButton.setTooltip(cuedeck::u8s(u8"Mute do bus no PA"));
  soloButton.setTooltip(cuedeck::u8s(u8"Solo-in-place: cala os outros buses no PA (não é PFL)"));
  styleToggle(muteButton, false, tokens::danger);
  styleToggle(soloButton, false, tokens::warning);
}

void MixerView::ChannelStrip::setSelected(bool shouldBeSelected)
{
  if (selected == shouldBeSelected)
    return;
  selected = shouldBeSelected;
  using namespace tokens;
  fxButton.setColour(juce::TextButton::buttonColourId, selected ? accent : surface);
  fxButton.setColour(juce::TextButton::textColourOffId, selected ? background : textSecondary);
  repaint();
}

void MixerView::ChannelStrip::mouseDown(const juce::MouseEvent&)
{
  owner.selectBus(busId);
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

juce::String MixerView::ChannelStrip::formatChainLabel(const cuedeck::persistence::BusDefinition& bus)
{
  const auto& effects = bus.pluginChain.plugins;
  if (effects.empty())
    return cuedeck::u8s(u8"FX: —");

  juce::StringArray names;
  for (const auto& effect : effects)
  {
    auto label = effect.name.isNotEmpty()
                   ? effect.name
                   : juce::File(effect.pluginIdentifier).getFileNameWithoutExtension();
    if (! effect.enabled)
      label += "*";
    names.add(label);
  }
  auto joined = names.joinIntoString(cuedeck::u8s(u8" → "));
  if (joined.length() > 42)
    joined = joined.substring(0, 39) + "...";
  return joined;
}

void MixerView::ChannelStrip::apply(const cuedeck::persistence::BusDefinition& bus,
                                    const cuedeck::audio::BusMeter& meter)
{
  updating = true;
  busId = bus.id;
  accent = tokens::fromHex(bus.accentHex);
  nameLabel.setText(bus.name, juce::dontSendNotification);
  deviceLabel.setText(cuedeck::u8s(u8"Saída: ") + bus.deviceLabel, juce::dontSendNotification);
  fxCountLabel.setText(formatChainLabel(bus), juce::dontSendNotification);
  fxCountLabel.setTooltip(formatChainLabel(bus));
  loudnessLabel.setText(
    "M " + juce::String(meter.momentaryLufs, 1)
      + "  S " + juce::String(meter.shortTermLufs, 1)
      + "  I " + juce::String(meter.integratedLufs, 1)
      + "  TP " + juce::String(meter.truePeakDb, 1),
    juce::dontSendNotification);
  loudnessLabel.setTooltip(
    cuedeck::u8s(u8"LUFS momentâneo / curto / integrado + True Peak (pós-cadeia e ganho). Hold TP: ")
      + juce::String(meter.truePeakHoldDb, 1) + " dBTP");
  if (cuedeck::ui::refresh::syncSliderFromModel(fader, bus.gainDb))
    gainLabel.setText(juce::String(bus.gainDb, 1) + " dB", juce::dontSendNotification);

  muted = bus.muted;
  solo = bus.solo;
  cuedeck::ui::refresh::syncToggleFromModel(muteButton, muted);
  cuedeck::ui::refresh::syncToggleFromModel(soloButton, solo);
  cuedeck::ui::refresh::syncToggleFromModel(limiterToggle, bus.masterLimiterEnabled);
  styleToggle(muteButton, muted, tokens::danger);
  styleToggle(soloButton, solo, tokens::warning);

  peakL = meter.peakL;
  peakR = meter.peakR;
  updating = false;
  repaint();
}

void MixerView::ChannelStrip::paint(juce::Graphics& g)
{
  using namespace tokens;

  auto bounds = getLocalBounds().toFloat();
  g.setColour(selected ? surface.brighter(0.08f) : surface);
  g.fillRoundedRectangle(bounds, 8.0f);
  g.setColour(selected ? accent : border);
  g.drawRoundedRectangle(bounds, 8.0f, selected ? 2.0f : 1.0f);

  auto accentBar = bounds.removeFromTop(3.0f).reduced(6.0f, 0.0f);
  g.setColour(accent);
  g.fillRoundedRectangle(accentBar, 1.5f);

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
  nameLabel.setBounds(header);

  deviceLabel.setBounds(area.removeFromTop(16));
  fxCountLabel.setBounds(area.removeFromTop(16));
  loudnessLabel.setBounds(area.removeFromTop(28));
  area.removeFromTop(2);

  auto toggles = area.removeFromRight(28);
  muteButton.setBounds(toggles.removeFromTop(22));
  toggles.removeFromTop(2);
  soloButton.setBounds(toggles.removeFromTop(22));
  toggles.removeFromTop(2);
  fxButton.setBounds(toggles.removeFromTop(22));
  toggles.removeFromTop(2);
  limiterToggle.setBounds(toggles.removeFromTop(22));
  toggles.removeFromTop(2);
  resetLufsButton.setBounds(toggles.removeFromTop(22));

  gainLabel.setBounds(area.removeFromBottom(20));
  area.removeFromBottom(4);

  area.removeFromLeft(24);
  fader.setBounds(area.reduced(4, 0));
}
}

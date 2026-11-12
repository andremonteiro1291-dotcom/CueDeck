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
  projectLabel.setTooltip(cuedeck::u8s(u8"Nome do projecto — renomear em Configurações → Geral"));
  addAndMakeVisible(projectLabel);

  savedLabel.setFont(segoe(12.0f));
  savedLabel.setJustificationType(juce::Justification::centredLeft);
  savedLabel.setTooltip(cuedeck::u8s(u8"Estado de gravação do JSON — ponto verde = guardado"));
  addAndMakeVisible(savedLabel);

  engineLabel.setFont(segoe(12.0f));
  engineLabel.setColour(juce::Label::textColourId, textSecondary);
  engineLabel.setJustificationType(juce::Justification::centredLeft);
  engineLabel.setTooltip(cuedeck::u8s(u8"Sample rate / resumo do motor (não é certificação de carga)"));
  addAndMakeVisible(engineLabel);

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
  setupMode(preparacaoButton, cuedeck::u8s(u8"Preparação"), 0);
  setupMode(espetaculoButton, cuedeck::u8s(u8"Espetáculo"), 1);
  setupMode(ensaioButton, cuedeck::u8s(u8"Ensaio"), 2);
  preparacaoButton.setTooltip(cuedeck::u8s(u8"Preparação — edição livre do projecto"));
  espetaculoButton.setTooltip(cuedeck::u8s(u8"Espetáculo — estrutura bloqueada; faders/mute/solo ao vivo"));
  ensaioButton.setTooltip(cuedeck::u8s(u8"Ensaio — clique na lista arma a standby"));
  applyMode(0, false);

  timecodeLabel.setFont(segoe(22.0f, juce::Font::bold));
  timecodeLabel.setColour(juce::Label::textColourId, text);
  timecodeLabel.setJustificationType(juce::Justification::centredRight);
  timecodeLabel.setTooltip(cuedeck::u8s(u8"Timecode HH:MM:SS:FF — posição actual (relógio interno ou frame LTC fixture; sem HW)"));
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

  // Ponto só com LOCK de frame LTC fixture (nunca verde permanente / sem HW).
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
  area.removeFromLeft(12);

  // Timecode à direita.
  auto right = area.removeFromRight(180);
  timecodeLabel.setBounds(right.removeFromTop(right.getHeight() / 2 + 4));
  timecodeMetaLabel.setBounds(right.withTrimmedRight(12));
  area.removeFromRight(12);

  // Preparação, Espetáculo, Ensaio — um só activo.
  const int gap = 4;
  int buttonW = 120;
  if (area.getWidth() < buttonW * 3 + gap * 2)
    buttonW = juce::jmax(64, (area.getWidth() - gap * 2) / 3);
  const int used = buttonW * 3 + gap * 2;
  auto modes = area.withSizeKeepingCentre(juce::jmin(used, area.getWidth()), area.getHeight());
  preparacaoButton.setBounds(modes.removeFromLeft(buttonW));
  modes.removeFromLeft(juce::jmin(gap, modes.getWidth()));
  espetaculoButton.setBounds(modes.removeFromLeft(juce::jmin(buttonW, modes.getWidth())));
  modes.removeFromLeft(juce::jmin(gap, modes.getWidth()));
  ensaioButton.setBounds(modes);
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
  mode = juce::jlimit(0, 2, mode);
  const bool changed = mode != selectedMode;
  selectedMode = mode;

  juce::TextButton* buttons[] = { &preparacaoButton, &espetaculoButton, &ensaioButton };
  for (int i = 0; i < 3; ++i)
  {
    buttons[i]->setToggleState(i == mode, juce::dontSendNotification);
    styleModeButton(*buttons[i]);
  }

  if (notify && changed && onModeChanged)
    onModeChanged(mode);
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

void TopBar::setTimecodeMeta(int frameRate, bool locked)
{
  timecodeLocked = locked;
  const auto fps = juce::String(juce::jmax(1, frameRate));
  if (locked)
  {
    timecodeMetaLabel.setText(cuedeck::u8s(u8"LTC · ") + fps + cuedeck::u8s(u8" fps · LOCK"),
                              juce::dontSendNotification);
    timecodeMetaLabel.setTooltip(cuedeck::u8s(
      u8"LOCK = frame LTC aplicado (fixture/software). Não certifica LTC/MTC físico."));
  }
  else
  {
    timecodeMetaLabel.setText(cuedeck::u8s(u8"TC interno · ") + fps
                                + cuedeck::u8s(u8" fps · sem lock HW"),
                              juce::dontSendNotification);
    timecodeMetaLabel.setTooltip(cuedeck::u8s(
      u8"TC interno a correr; o tick não inventa LOCK. Sem certificação de hardware."));
  }
  repaint();
}
}

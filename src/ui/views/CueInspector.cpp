#include "ui/views/CueInspector.h"

#include "ui/LookAndFeelTokens.h"

#include <cmath>

namespace cuedeck::ui
{
void CueInspector::WaveformPanel::setDuration(double sec)
{
  durationSec = juce::jmax(0.1, sec);
  repaint();
}

void CueInspector::WaveformPanel::paint(juce::Graphics& g)
{
  auto r = getLocalBounds().toFloat().reduced(1.0f);
  g.setColour(tokens::background);
  g.fillRoundedRectangle(r, 6.0f);
  g.setColour(tokens::border);
  g.drawRoundedRectangle(r, 6.0f, 1.0f);

  auto wave = r.reduced(8.0f, 14.0f);
  const float midY = wave.getCentreY();
  const int bars = juce::jmax(24, (int) (wave.getWidth() / 3.0f));
  const float barW = wave.getWidth() / (float) bars;
  const double seed = durationSec * 17.13;

  g.setColour(tokens::accent.withAlpha(0.85f));
  for (int i = 0; i < bars; ++i)
  {
    const double t = (double) i / (double) juce::jmax(1, bars - 1);
    const double env = 0.35 + 0.65 * std::sin(t * juce::MathConstants<double>::pi);
    const double n = std::sin(seed + t * 37.7) * 0.35
                   + std::sin(seed * 0.7 + t * 71.3) * 0.25
                   + std::sin(seed * 1.3 + t * 13.1) * 0.15;
    const float amp = (float) juce::jlimit(0.08, 1.0, env * (0.55 + n));
    const float h = wave.getHeight() * 0.5f * amp;
    const float x = wave.getX() + (float) i * barW;
    g.fillRoundedRectangle(x + 0.5f, midY - h, juce::jmax(1.5f, barW - 1.0f), h * 2.0f, 1.0f);
  }

  // Playhead (início — inspector estático)
  g.setColour(tokens::text.withAlpha(0.7f));
  g.drawLine(wave.getX() + 2.0f, wave.getY(), wave.getX() + 2.0f, wave.getBottom(), 1.5f);

  g.setColour(tokens::textSecondary);
  g.setFont(juce::FontOptions(10.0f));
  g.drawText("00:00.0",
             (int) r.getX() + 6, (int) r.getBottom() - 14, 56, 12,
             juce::Justification::centredLeft, false);
  g.drawText(CueInspector::formatDuration(durationSec),
             (int) r.getRight() - 62, (int) r.getBottom() - 14, 56, 12,
             juce::Justification::centredRight, false);
}

CueInspector::CueInspector()
{
  using namespace tokens;

  headerLabel.setText("Inspector do Cue", juce::dontSendNotification);
  headerLabel.setFont(juce::FontOptions(15.0f, juce::Font::bold));
  headerLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(headerLabel);

  cueMetaLabel.setText("Nenhum cue seleccionado", juce::dontSendNotification);
  cueMetaLabel.setFont(juce::FontOptions(18.0f, juce::Font::bold));
  cueMetaLabel.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(cueMetaLabel);

  mediaLabel.setText("Ficheiro: —", juce::dontSendNotification);
  mediaLabel.setColour(juce::Label::textColourId, textSecondary);
  mediaLabel.setFont(juce::FontOptions(12.0f));
  addAndMakeVisible(mediaLabel);

  addAndMakeVisible(waveform);

  auto styleLabel = [](juce::Label& l, const juce::String& t)
  {
    l.setText(t, juce::dontSendNotification);
    l.setColour(juce::Label::textColourId, tokens::textSecondary);
    l.setFont(juce::FontOptions(12.0f));
  };

  styleLabel(nameLabel, "Nome");
  styleLabel(gainLabel, "Ganho");
  styleLabel(fadeLabel, "Fade");
  styleLabel(outputLabel, "Saída");
  addAndMakeVisible(nameLabel);
  addAndMakeVisible(gainLabel);
  addAndMakeVisible(fadeLabel);
  addAndMakeVisible(outputLabel);

  nameEditor.setMultiLine(false);
  nameEditor.setReturnKeyStartsNewLine(false);
  nameEditor.setScrollbarsShown(false);
  nameEditor.setCaretVisible(true);
  nameEditor.setPopupMenuEnabled(true);
  nameEditor.setFont(juce::Font(juce::FontOptions(14.0f)));
  nameEditor.setIndents(8, 4);
  nameEditor.setColour(juce::TextEditor::backgroundColourId, surface);
  nameEditor.setColour(juce::TextEditor::textColourId, text);
  nameEditor.setColour(juce::TextEditor::highlightColourId, accent.withAlpha(0.35f));
  nameEditor.setColour(juce::TextEditor::highlightedTextColourId, text);
  nameEditor.setColour(juce::TextEditor::outlineColourId, border);
  nameEditor.setColour(juce::TextEditor::focusedOutlineColourId, accent);
  nameEditor.setColour(juce::CaretComponent::caretColourId, text);
  nameEditor.onReturnKey = [this] { commitCueName(); };
  nameEditor.onFocusLost = [this] { commitCueName(); };
  addAndMakeVisible(nameEditor);

  auto styleSlider = [](juce::Slider& s)
  {
    s.setSliderStyle(juce::Slider::LinearHorizontal);
    s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    s.setColour(juce::Slider::backgroundColourId, tokens::surface);
    s.setColour(juce::Slider::trackColourId, tokens::accent);
    s.setColour(juce::Slider::thumbColourId, tokens::text);
  };

  gainSlider.setRange(-60.0, 12.0, 0.1);
  styleSlider(gainSlider);
  gainSlider.onValueChange = [this]
  {
    gainValueLabel.setText(juce::String(gainSlider.getValue(), 1) + " dB",
                           juce::dontSendNotification);
    emitGainFade();
  };
  addAndMakeVisible(gainSlider);

  fadeSlider.setRange(0.0, 10.0, 0.1);
  styleSlider(fadeSlider);
  fadeSlider.onValueChange = [this]
  {
    fadeValueLabel.setText(juce::String(fadeSlider.getValue(), 1) + " s",
                           juce::dontSendNotification);
    emitGainFade();
  };
  addAndMakeVisible(fadeSlider);

  gainValueLabel.setJustificationType(juce::Justification::centred);
  gainValueLabel.setColour(juce::Label::backgroundColourId, surface);
  gainValueLabel.setColour(juce::Label::textColourId, text);
  gainValueLabel.setColour(juce::Label::outlineColourId, border);
  gainValueLabel.setFont(juce::FontOptions(12.0f, juce::Font::bold));
  addAndMakeVisible(gainValueLabel);

  fadeValueLabel.setJustificationType(juce::Justification::centred);
  fadeValueLabel.setColour(juce::Label::backgroundColourId, surface);
  fadeValueLabel.setColour(juce::Label::textColourId, text);
  fadeValueLabel.setColour(juce::Label::outlineColourId, border);
  fadeValueLabel.setFont(juce::FontOptions(12.0f, juce::Font::bold));
  addAndMakeVisible(fadeValueLabel);

  outputCombo.setColour(juce::ComboBox::backgroundColourId, surface);
  outputCombo.setColour(juce::ComboBox::outlineColourId, border);
  outputCombo.setColour(juce::ComboBox::textColourId, text);
  outputCombo.setColour(juce::ComboBox::arrowColourId, textSecondary);
  setOutputOptions({});
  outputCombo.onChange = [this]
  {
    if (suppressNotify || ! current.has_value() || ! onOutputChanged)
      return;
    const auto label = outputCombo.getText();
    juce::String busId = "bus.pa";
    if (label.equalsIgnoreCase("PALCO")) busId = "bus.palco";
    else if (label.equalsIgnoreCase("CLICK")) busId = "bus.click";
    else if (label.equalsIgnoreCase("BROADCAST")) busId = "bus.broadcast";
    else if (label.equalsIgnoreCase("PREVIEW")) busId = "bus.preview";
    else if (label.containsIgnoreCase("PALCO") && label.containsIgnoreCase("PA")) busId = "bus.pa";
    onOutputChanged(current->id, busId);
  };
  addAndMakeVisible(outputCombo);

  syncControlsFromCue();
}

void CueInspector::paint(juce::Graphics& g)
{
  g.fillAll(tokens::panel);
  g.setColour(tokens::border);
  g.drawLine(0.0f, 0.0f, 0.0f, (float) getHeight(), 1.0f);
}

bool CueInspector::isInterestedInFileDrag(const juce::StringArray& files)
{
  for (const auto& f : files)
  {
    const auto ext = juce::File(f).getFileExtension().toLowerCase();
    if (ext == ".wav" || ext == ".aiff" || ext == ".aif" || ext == ".flac"
        || ext == ".mp3" || ext == ".ogg")
      return true;
  }
  return false;
}

void CueInspector::filesDropped(const juce::StringArray& files, int, int)
{
  if (files.isEmpty() || ! onFileDropped)
    return;
  onFileDropped(juce::File(files[0]));
}

void CueInspector::resized()
{
  auto area = getLocalBounds().reduced(14, 12);
  headerLabel.setBounds(area.removeFromTop(22));
  area.removeFromTop(6);
  cueMetaLabel.setBounds(area.removeFromTop(26));
  area.removeFromTop(6);
  nameLabel.setBounds(area.removeFromTop(16));
  nameEditor.setBounds(area.removeFromTop(28));
  area.removeFromTop(8);
  mediaLabel.setBounds(area.removeFromTop(18));
  area.removeFromTop(8);
  waveform.setBounds(area.removeFromTop(110));
  area.removeFromTop(16);

  auto placeSliderRow = [&](juce::Label& name, juce::Slider& slider, juce::Label& value)
  {
    auto row = area.removeFromTop(36);
    name.setBounds(row.removeFromTop(16));
    auto controls = row;
    value.setBounds(controls.removeFromRight(72));
    controls.removeFromRight(8);
    slider.setBounds(controls);
    area.removeFromTop(10);
  };

  placeSliderRow(gainLabel, gainSlider, gainValueLabel);
  placeSliderRow(fadeLabel, fadeSlider, fadeValueLabel);

  auto outRow = area.removeFromTop(52);
  outputLabel.setBounds(outRow.removeFromTop(16));
  outputCombo.setBounds(outRow.removeFromTop(28));
}

void CueInspector::setCue(const cuedeck::persistence::CueDefinition* cue)
{
  if (cue != nullptr && current.has_value() && current->id == cue->id)
  {
    if (gainSlider.isMouseButtonDown() || fadeSlider.isMouseButtonDown())
      return;

    const bool sameCore = current->mediaPath == cue->mediaPath
                       && std::abs(current->gainDb - cue->gainDb) < 0.05
                       && std::abs(current->fadeSec - cue->fadeSec) < 0.05
                       && (current->busSends.empty() == cue->busSends.empty())
                       && current->name == cue->name;
    // Com foco, o texto em edição manda. Sem foco, um editor desactualizado
    // (nome rejeitado ou alterado fora) tem de ser reposto.
    const bool editorAgrees = nameEditor.hasKeyboardFocus(true)
                           || nameEditor.getText() == cue->name;
    if (sameCore && editorAgrees)
      return;
  }

  if (cue == nullptr)
  {
    if (nameEditor.hasKeyboardFocus(true))
      commitCueName();

    current.reset();
    cueMetaLabel.setText("Nenhum cue seleccionado", juce::dontSendNotification);
    mediaLabel.setText("Ficheiro: —", juce::dontSendNotification);
    waveform.setDuration(30.0);
    syncControlsFromCue();
    if (! nameEditor.hasKeyboardFocus(true))
      nameEditor.setText({}, juce::dontSendNotification);
    return;
  }

  const bool editingThisCue = nameEditor.hasKeyboardFocus(true)
                            && current.has_value()
                            && current->id == cue->id;

  current = *cue;
  cueMetaLabel.setText(cue->name, juce::dontSendNotification);
  if (! editingThisCue)
    nameEditor.setText(cue->name, juce::dontSendNotification);
  mediaLabel.setText("Ficheiro: " + juce::File(cue->mediaPath).getFileName(),
                     juce::dontSendNotification);
  headerLabel.setText("Inspector do Cue  ·  Cue " + cue->number, juce::dontSendNotification);
  waveform.setDuration(cue->durationSec);
  syncControlsFromCue();
}

void CueInspector::setOutputOptions(const juce::StringArray& options)
{
  const juce::String previous = outputCombo.getText();
  outputCombo.clear(juce::dontSendNotification);

  juce::StringArray opts = options;
  if (opts.isEmpty())
    opts.addArray({ "PA", "PALCO", "PA + PALCO", "CLICK", "BROADCAST", "PREVIEW" });

  for (int i = 0; i < opts.size(); ++i)
    outputCombo.addItem(opts[i], i + 1);

  if (previous.isNotEmpty())
    outputCombo.setText(previous, juce::dontSendNotification);
  else
    outputCombo.setSelectedItemIndex(0, juce::dontSendNotification);
}

void CueInspector::emitGainFade()
{
  if (suppressNotify || ! current.has_value())
    return;
  if (onGainFadeChanged)
    onGainFadeChanged(current->id, gainSlider.getValue(), fadeSlider.getValue());
}

void CueInspector::commitCueName()
{
  if (suppressNotify || ! current.has_value() || ! onNameChanged)
    return;

  // Cópias locais: o callback pode voltar a entrar em setCue e substituir `current`.
  const auto cueId = current->id;
  const auto newName = nameEditor.getText();
  onNameChanged(cueId, newName);
}

void CueInspector::syncControlsFromCue()
{
  suppressNotify = true;

  if (! current.has_value())
  {
    gainSlider.setValue(0.0, juce::dontSendNotification);
    fadeSlider.setValue(0.0, juce::dontSendNotification);
    gainValueLabel.setText("0.0 dB", juce::dontSendNotification);
    fadeValueLabel.setText("0.0 s", juce::dontSendNotification);
    outputCombo.setEnabled(false);
    gainSlider.setEnabled(false);
    fadeSlider.setEnabled(false);
    nameEditor.setEnabled(false);
    suppressNotify = false;
    return;
  }

  gainSlider.setEnabled(true);
  fadeSlider.setEnabled(true);
  outputCombo.setEnabled(true);
  nameEditor.setEnabled(true);

  gainSlider.setValue(current->gainDb, juce::dontSendNotification);
  fadeSlider.setValue(current->fadeSec, juce::dontSendNotification);
  gainValueLabel.setText(juce::String(current->gainDb, 1) + " dB", juce::dontSendNotification);
  fadeValueLabel.setText(juce::String(current->fadeSec, 1) + " s", juce::dontSendNotification);

  juce::String label = "PA";
  if (! current->busSends.empty())
  {
    juce::StringArray parts;
    for (const auto& s : current->busSends)
      parts.addIfNotAlreadyThere(busIdToLabel(s.busId));
    label = parts.joinIntoString(" + ");
  }
  outputCombo.setText(label, juce::dontSendNotification);

  suppressNotify = false;
}

juce::String CueInspector::formatDuration(double sec)
{
  sec = juce::jmax(0.0, sec);
  const int totalTenths = (int) std::llround(sec * 10.0);
  const int mins = totalTenths / 600;
  const int secs = (totalTenths / 10) % 60;
  const int tenths = totalTenths % 10;
  return juce::String::formatted("%02d:%02d.%d", mins, secs, tenths);
}

juce::String CueInspector::busIdToLabel(const juce::String& busId)
{
  auto id = busId.fromLastOccurrenceOf(".", false, false).toUpperCase();
  return id.isNotEmpty() ? id : busId.toUpperCase();
}
}

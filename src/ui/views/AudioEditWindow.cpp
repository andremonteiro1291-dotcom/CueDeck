#include "ui/views/AudioEditWindow.h"
#include "audio/AudioEditCache.h"
#include "app/Utf8.h"
#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
AudioEditWindow::Content::Content()
{
  using namespace tokens;
  auto style = [](juce::TextButton& b)
  {
    b.setColour(juce::TextButton::buttonColourId, surface);
    b.setColour(juce::TextButton::textColourOffId, text);
  };

  titleLabel.setColour(juce::Label::textColourId, text);
  titleLabel.setFont(juce::FontOptions(16.0f, juce::Font::bold));
  addAndMakeVisible(titleLabel);

  selectionLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(selectionLabel);

  waveformPlaceholder.setText(cuedeck::u8s(u8"Forma de onda (placeholder)"), juce::dontSendNotification);
  waveformPlaceholder.setJustificationType(juce::Justification::centred);
  waveformPlaceholder.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(waveformPlaceholder);

  removeBtn.setButtonText(cuedeck::u8s(u8"Remover"));
  silenceBtn.setButtonText(cuedeck::u8s(u8"Silenciar"));
  keepBtn.setButtonText(cuedeck::u8s(u8"Manter"));
  gainBtn.setButtonText(cuedeck::u8s(u8"Ganho -6dB"));
  undoBtn.setButtonText("Undo");
  applyBtn.setButtonText(cuedeck::u8s(u8"Aplicar"));
  cancelBtn.setButtonText(cuedeck::u8s(u8"Cancelar"));
  exportBtn.setButtonText(cuedeck::u8s(u8"Exportar WAV"));

  for (auto* b : { &removeBtn, &silenceBtn, &keepBtn, &gainBtn, &undoBtn, &applyBtn, &cancelBtn, &exportBtn })
  {
    style(*b);
    addAndMakeVisible(*b);
  }

  removeBtn.onClick = [this] { applyOp(&cuedeck::audio::AudioEditOps::deleteRange); };
  silenceBtn.onClick = [this] { applyOp(&cuedeck::audio::AudioEditOps::silenceRange); };
  keepBtn.onClick = [this] { applyOp(&cuedeck::audio::AudioEditOps::keepRange); };
  gainBtn.onClick = [this] { applyGainMinus6(); };
  undoBtn.onClick = [this]
  {
    if (undoStack.empty())
      return;
    doc = undoStack.back();
    undoStack.pop_back();
    dirty = ! undoStack.empty();
    updateSelectionLabels();
    repaint();
  };
  applyBtn.onClick = [this]
  {
    if (onApplyClicked)
      onApplyClicked();
  };
  cancelBtn.onClick = [this]
  {
    if (onCancelClicked)
      onCancelClicked();
  };
  exportBtn.onClick = [this]
  {
    if (onExportClicked)
      onExportClicked();
  };
}

void AudioEditWindow::Content::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
  auto wave = waveformPlaceholder.getBounds().toFloat().expanded(0, 4);
  g.setColour(tokens::surface);
  g.fillRoundedRectangle(wave, 6.0f);
  g.setColour(tokens::border);
  g.drawRoundedRectangle(wave, 6.0f, 1.0f);
}

void AudioEditWindow::Content::resized()
{
  auto area = getLocalBounds().reduced(12);
  titleLabel.setBounds(area.removeFromTop(24));
  area.removeFromTop(6);
  selectionLabel.setBounds(area.removeFromTop(20));
  area.removeFromTop(8);
  auto buttons = area.removeFromBottom(36);
  area.removeFromBottom(8);
  waveformPlaceholder.setBounds(area);

  const int gap = 6;
  const int n = 8;
  const int w = juce::jmax(70, (buttons.getWidth() - gap * (n - 1)) / n);
  auto place = [&](juce::TextButton& b)
  {
    b.setBounds(buttons.removeFromLeft(w));
    buttons.removeFromLeft(gap);
  };
  place(removeBtn);
  place(silenceBtn);
  place(keepBtn);
  place(gainBtn);
  place(undoBtn);
  place(applyBtn);
  place(cancelBtn);
  exportBtn.setBounds(buttons);
}

void AudioEditWindow::Content::load(const cuedeck::persistence::CueDefinition& cue,
                                   const juce::File& mediaFile)
{
  cueIdValue = cue.id;
  media = mediaFile;
  undoStack.clear();
  dirty = false;

  if (cue.audioEdit.has_value() && ! cue.audioEdit->isEmpty())
    doc = *cue.audioEdit;
  else
  {
    const double len = cue.durationSec > 0.0 ? cue.durationSec : 10.0;
    doc = cuedeck::audio::AudioEditDocument::fromLegacyRegion(
      cue.startSec, cue.endSec, len, 48000, 2);
  }

  selStart = 0;
  selEnd = doc.totalSamples();
  titleLabel.setText(cue.number + " — " + cue.name, juce::dontSendNotification);
  updateSelectionLabels();
  repaint();
}

void AudioEditWindow::Content::pushUndo()
{
  undoStack.push_back(doc);
  if (undoStack.size() > 32)
    undoStack.erase(undoStack.begin());
}

void AudioEditWindow::Content::updateSelectionLabels()
{
  const double sr = juce::jmax(1, doc.sampleRate);
  const double a = (double) selStart / sr;
  const double b = (double) selEnd / sr;
  selectionLabel.setText(
    cuedeck::u8s(u8"Selecção: ") + juce::String(a, 3) + " s → " + juce::String(b, 3)
      + " s  |  " + cuedeck::u8s(u8"Duração editada: ") + juce::String(doc.durationSec(), 3) + " s",
    juce::dontSendNotification);
}

void AudioEditWindow::Content::applyOp(bool (*op)(cuedeck::audio::AudioEditDocument&, int64_t, int64_t))
{
  if (selEnd <= selStart || op == nullptr)
    return;
  pushUndo();
  if (! op(doc, selStart, selEnd))
  {
    undoStack.pop_back();
    return;
  }
  dirty = true;
  selStart = 0;
  selEnd = doc.totalSamples();
  updateSelectionLabels();
  repaint();
}

void AudioEditWindow::Content::applyGainMinus6()
{
  if (selEnd <= selStart)
    return;
  pushUndo();
  if (! cuedeck::audio::AudioEditOps::applyGainDb(doc, selStart, selEnd, -6.0))
  {
    undoStack.pop_back();
    return;
  }
  dirty = true;
  updateSelectionLabels();
}

AudioEditWindow::AudioEditWindow()
  : juce::DocumentWindow(cuedeck::u8s(u8"Editar áudio"),
                         tokens::panel,
                         juce::DocumentWindow::closeButton | juce::DocumentWindow::maximiseButton)
{
  setUsingNativeTitleBar(true);
  setResizable(true, true);
  setContentNonOwned(&content, false);
  content.setSize(720, 420);
  setContentComponentSize(720, 420);

  content.onApplyClicked = [this]
  {
    if (onApply)
      onApply(content.cueId(), content.currentDoc());
    setVisible(false);
  };
  content.onCancelClicked = [this]
  {
    if (onCancelled)
      onCancelled();
    setVisible(false);
  };
}

AudioEditWindow::~AudioEditWindow()
{
  clearContentComponent();
}

void AudioEditWindow::openForCue(const cuedeck::persistence::CueDefinition& cue,
                                const juce::File& mediaFile)
{
  content.load(cue, mediaFile);
  content.onExportClicked = [this, mediaFile]
  {
    auto chooser = std::make_shared<juce::FileChooser>(
      cuedeck::u8s(u8"Exportar WAV editado"),
      juce::File(),
      "*.wav");
    if (! chooser->browseForFileToSave(true))
      return;
    auto dest = chooser->getResult();
    if (! dest.hasFileExtension(".wav"))
      dest = dest.withFileExtension(".wav");

    cuedeck::audio::AudioEditCache::RenderRequest req;
    req.sourceFile = mediaFile;
    req.document = content.currentDoc();
    req.outputFile = dest;
    req.bitsPerSample = 24;
    juce::String error;
    if (! cuedeck::audio::AudioEditCache::renderToWav(req, error))
    {
      juce::AlertWindow::showMessageBoxAsync(
        juce::AlertWindow::WarningIcon,
        cuedeck::u8s(u8"Exportar WAV"),
        error);
    }
  };
  setVisible(true);
  toFront(true);
}

void AudioEditWindow::closeWindow()
{
  setVisible(false);
}

void AudioEditWindow::closeButtonPressed()
{
  if (onCancelled)
    onCancelled();
  setVisible(false);
}
}

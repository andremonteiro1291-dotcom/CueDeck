#include "ui/views/AudioEditWindow.h"
#include "audio/AudioEditCache.h"
#include "app/Utf8.h"
#include "ui/LookAndFeelTokens.h"
#include "ui/TimeFormat.h"

namespace cuedeck::ui
{
namespace
{
constexpr int kBins = 1024;

void drawEdgeHandle(juce::Graphics& g, float x, float height, juce::Colour colour, bool isStart)
{
  // Padrão visual tipo sample editors MIT: linha + «orelha» triangular no topo.
  g.setColour(colour.withAlpha(0.95f));
  g.drawLine(x, 0.0f, x, height, 2.0f);

  juce::Path ear;
  const float earH = 10.0f;
  const float earW = 8.0f;
  if (isStart)
  {
    ear.startNewSubPath(x, 0.0f);
    ear.lineTo(x + earW, 0.0f);
    ear.lineTo(x, earH);
  }
  else
  {
    ear.startNewSubPath(x, 0.0f);
    ear.lineTo(x - earW, 0.0f);
    ear.lineTo(x, earH);
  }
  ear.closeSubPath();
  g.fillPath(ear);

  // Base pequena para grip.
  g.fillRoundedRectangle(isStart ? x : x - 4.0f, height - 8.0f, 4.0f, 8.0f, 1.5f);
}
}

AudioEditWindow::WaveformCanvas::WaveformCanvas()
  : juce::Thread("AudioEditWave")
{
}

AudioEditWindow::WaveformCanvas::~WaveformCanvas()
{
  generation.fetch_add(1);
  stopThread(2000);
}

void AudioEditWindow::WaveformCanvas::setMedia(const juce::File& file)
{
  generation.fetch_add(1);
  stopThread(1500);
  {
    const juce::ScopedLock sl(lock);
    mediaFile = file;
    mins.clear();
    maxs.clear();
  }
  playheadSample = -1;
  if (file.existsAsFile())
    startThread(juce::Thread::Priority::background);
  repaint();
}

void AudioEditWindow::WaveformCanvas::setSelection(int64_t start, int64_t end, int sr, int64_t total)
{
  selStart = juce::jmin(start, end);
  selEnd = juce::jmax(start, end);
  sampleRate = juce::jmax(1, sr);
  totalSamples = juce::jmax<int64_t>(1, total);
  if (viewEnd <= viewStart || viewEnd > totalSamples)
  {
    viewStart = 0;
    viewEnd = totalSamples;
  }
  repaint();
}

void AudioEditWindow::WaveformCanvas::setPlayheadSample(int64_t sample)
{
  playheadSample = sample;
  repaint();
}

void AudioEditWindow::WaveformCanvas::run()
{
  const int gen = generation.load();
  juce::File file;
  {
    const juce::ScopedLock sl(lock);
    file = mediaFile;
  }
  if (! file.existsAsFile())
    return;

  juce::AudioFormatManager formats;
  formats.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
  if (reader == nullptr || reader->lengthInSamples <= 0)
    return;

  std::vector<float> localMin((size_t) kBins, 0.0f);
  std::vector<float> localMax((size_t) kBins, 0.0f);
  std::vector<char> seen((size_t) kBins, 0);
  const int channels = juce::jmin(8, (int) reader->numChannels);
  constexpr int chunk = 8192;
  juce::AudioBuffer<float> buffer(channels, chunk);
  const auto total = reader->lengthInSamples;

  for (juce::int64 pos = 0; pos < total; pos += chunk)
  {
    if (threadShouldExit() || generation.load() != gen)
      return;
    const int count = (int) juce::jmin((juce::int64) chunk, total - pos);
    if (! reader->read(buffer.getArrayOfWritePointers(), buffer.getNumChannels(), pos, count))
      return;
    for (int i = 0; i < count; ++i)
    {
      float lo = buffer.getSample(0, i);
      float hi = lo;
      for (int ch = 1; ch < channels; ++ch)
      {
        const float s = buffer.getSample(ch, i);
        lo = juce::jmin(lo, s);
        hi = juce::jmax(hi, s);
      }
      int bin = (int) (((pos + i) * kBins) / juce::jmax((juce::int64) 1, total));
      bin = juce::jlimit(0, kBins - 1, bin);
      if (seen[(size_t) bin] == 0)
      {
        localMin[(size_t) bin] = lo;
        localMax[(size_t) bin] = hi;
        seen[(size_t) bin] = 1;
      }
      else
      {
        localMin[(size_t) bin] = juce::jmin(localMin[(size_t) bin], lo);
        localMax[(size_t) bin] = juce::jmax(localMax[(size_t) bin], hi);
      }
    }
  }

  if (generation.load() != gen)
    return;
  {
    const juce::ScopedLock sl(lock);
    mins = std::move(localMin);
    maxs = std::move(localMax);
    sampleRate = (int) reader->sampleRate;
    totalSamples = reader->lengthInSamples;
    viewStart = 0;
    viewEnd = totalSamples;
  }
  juce::MessageManager::callAsync([safe = juce::Component::SafePointer<WaveformCanvas>(this)]
  {
    if (safe != nullptr)
      safe->repaint();
  });
}

int64_t AudioEditWindow::WaveformCanvas::sampleAtX(float x) const
{
  const float w = (float) juce::jmax(1, getWidth());
  const double t = juce::jlimit(0.0, 1.0, (double) x / (double) w);
  return viewStart + (int64_t) std::llround(t * (double) juce::jmax<int64_t>(1, viewEnd - viewStart));
}

float AudioEditWindow::WaveformCanvas::xAtSample(int64_t s) const
{
  const auto span = juce::jmax<int64_t>(1, viewEnd - viewStart);
  const float t = (float) ((double) (s - viewStart) / (double) span);
  return t * (float) getWidth();
}

AudioEditWindow::WaveformCanvas::DragMode AudioEditWindow::WaveformCanvas::hitTestEdge(float x) const
{
  const float x0 = xAtSample(selStart);
  const float x1 = xAtSample(selEnd);
  const float d0 = std::abs(x - x0);
  const float d1 = std::abs(x - x1);
  if (d0 <= kHandleHitPx && d0 <= d1)
    return DragMode::moveStart;
  if (d1 <= kHandleHitPx)
    return DragMode::moveEnd;
  return DragMode::none;
}

void AudioEditWindow::WaveformCanvas::notifySelection()
{
  if (onSelectionChanged)
    onSelectionChanged(selStart, selEnd);
}

void AudioEditWindow::WaveformCanvas::paint(juce::Graphics& g)
{
  g.fillAll(tokens::surface);
  g.setColour(tokens::border);
  g.drawRect(getLocalBounds(), 1);

  std::vector<float> localMin, localMax;
  int64_t vs = 0, ve = 1, tot = 1;
  {
    const juce::ScopedLock sl(lock);
    localMin = mins;
    localMax = maxs;
    vs = viewStart;
    ve = viewEnd;
    tot = juce::jmax<int64_t>(1, totalSamples);
  }

  if (localMin.empty())
  {
    g.setColour(tokens::textSecondary);
    g.drawText(cuedeck::u8s(u8"A carregar onda…"), getLocalBounds(), juce::Justification::centred);
    return;
  }

  const float mid = (float) getHeight() * 0.5f;
  const float amp = (float) getHeight() * 0.42f;
  const int w = getWidth();
  const float h = (float) getHeight();
  juce::Path path;
  bool started = false;
  for (int x = 0; x < w; ++x)
  {
    const double t0 = (double) x / (double) juce::jmax(1, w);
    const double t1 = (double) (x + 1) / (double) juce::jmax(1, w);
    const int64_t s0 = vs + (int64_t) (t0 * (ve - vs));
    const int64_t s1 = vs + (int64_t) (t1 * (ve - vs));
    const int b0 = (int) ((s0 * kBins) / tot);
    const int b1 = (int) ((s1 * kBins) / tot);
    float lo = 1.0f, hi = -1.0f;
    for (int b = juce::jmax(0, b0); b <= juce::jmin(kBins - 1, juce::jmax(b0, b1)); ++b)
    {
      lo = juce::jmin(lo, localMin[(size_t) b]);
      hi = juce::jmax(hi, localMax[(size_t) b]);
    }
    const float y0 = mid - hi * amp;
    const float y1 = mid - lo * amp;
    if (! started)
    {
      path.startNewSubPath((float) x, y0);
      started = true;
    }
    else
      path.lineTo((float) x, y0);
    path.lineTo((float) x, y1);
  }
  g.setColour(tokens::accent.withAlpha(0.85f));
  g.strokePath(path, juce::PathStrokeType(1.0f));

  const float x0 = xAtSample(selStart);
  const float x1 = xAtSample(selEnd);
  const float left = juce::jmin(x0, x1);
  const float right = juce::jmax(x0, x1);

  // Fora da região — escurecido (feedback claro do intervalo activo).
  g.setColour(tokens::background.withAlpha(0.55f));
  if (left > 0.0f)
    g.fillRect(0.0f, 0.0f, left, h);
  if (right < (float) w)
    g.fillRect(right, 0.0f, (float) w - right, h);

  // Interior da região.
  g.setColour(tokens::accent.withAlpha(0.14f));
  g.fillRect(left, 0.0f, juce::jmax(1.0f, right - left), h);

  // Handles: início = accent (ciano), fim = warning (âmbar).
  drawEdgeHandle(g, x0, h, tokens::accent, true);
  drawEdgeHandle(g, x1, h, tokens::warning, false);

  g.setColour(tokens::accent);
  g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
  g.drawText("IN", juce::Rectangle<float>(x0 + 4.0f, 2.0f, 28.0f, 12.0f),
             juce::Justification::centredLeft, false);
  g.setColour(tokens::warning);
  g.drawText("OUT", juce::Rectangle<float>(x1 - 32.0f, 2.0f, 30.0f, 12.0f),
             juce::Justification::centredRight, false);

  // Playhead (seek) — independente da região.
  if (playheadSample >= 0 && playheadSample <= totalSamples)
  {
    const float xp = xAtSample(playheadSample);
    g.setColour(tokens::playing);
    g.drawLine(xp, 0.0f, xp, h, 1.5f);
  }
}

void AudioEditWindow::WaveformCanvas::mouseDown(const juce::MouseEvent& e)
{
  // Só handles IN/OUT — sem criar região por arrasto livre.
  dragMode = hitTestEdge((float) e.x);
  repaint();
}

void AudioEditWindow::WaveformCanvas::mouseDrag(const juce::MouseEvent& e)
{
  if (dragMode == DragMode::none || dragMode == DragMode::create)
    return;
  const int64_t s = juce::jlimit<int64_t>(0, totalSamples, sampleAtX((float) e.x));
  if (dragMode == DragMode::moveStart)
    selStart = juce::jlimit<int64_t>(0, selEnd, s);
  else if (dragMode == DragMode::moveEnd)
    selEnd = juce::jlimit<int64_t>(selStart, totalSamples, s);
  notifySelection();
  repaint();
}

void AudioEditWindow::WaveformCanvas::mouseUp(const juce::MouseEvent&)
{
  if (selEnd < selStart)
    std::swap(selStart, selEnd);
  if (selEnd == selStart && totalSamples > 0)
    selEnd = juce::jmin(totalSamples, selStart + juce::jmax<int64_t>(1, sampleRate / 100));
  dragMode = DragMode::none;
  notifySelection();
  repaint();
}

void AudioEditWindow::WaveformCanvas::mouseMove(const juce::MouseEvent& e)
{
  const auto hit = hitTestEdge((float) e.x);
  setMouseCursor(hit != DragMode::none ? juce::MouseCursor::LeftRightResizeCursor
                                       : juce::MouseCursor::NormalCursor);
}

void AudioEditWindow::WaveformCanvas::mouseWheelMove(const juce::MouseEvent& e,
                                                     const juce::MouseWheelDetails& wheel)
{
  const auto span = juce::jmax<int64_t>(1, viewEnd - viewStart);
  const double factor = wheel.deltaY > 0 ? 0.8 : 1.25;
  auto newSpan = (int64_t) std::llround((double) span * factor);
  newSpan = juce::jlimit<int64_t>(sampleRate / 10, totalSamples, newSpan);
  const int64_t centre = sampleAtX((float) e.x);
  viewStart = juce::jlimit<int64_t>(0, totalSamples - newSpan, centre - newSpan / 2);
  viewEnd = viewStart + newSpan;
  repaint();
}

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

  seekLabel.setText(cuedeck::u8s(u8"Posição"), juce::dontSendNotification);
  seekLabel.setColour(juce::Label::textColourId, textSecondary);
  seekLabel.setFont(juce::FontOptions(12.0f));
  addAndMakeVisible(seekLabel);

  seekSlider.setRange(0.0, 1.0, 0.0);
  seekSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  seekSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 22);
  seekSlider.setColour(juce::Slider::backgroundColourId, surface);
  seekSlider.setColour(juce::Slider::trackColourId, playing);
  seekSlider.setColour(juce::Slider::thumbColourId, text);
  seekSlider.setColour(juce::Slider::textBoxTextColourId, text);
  seekSlider.setColour(juce::Slider::textBoxBackgroundColourId, background);
  seekSlider.setColour(juce::Slider::textBoxOutlineColourId, border);
  seekSlider.textFromValueFunction = [](double v) { return formatDurationClock(v); };
  seekSlider.valueFromTextFunction = [](const juce::String& t) { return parseDurationClock(t); };
  seekSlider.setTooltip(cuedeck::u8s(
      u8"Barra de posição (seek) — independente da região IN/OUT. Clique ou arraste."));
  seekSlider.onValueChange = [this]
  {
    if (suppressSeek)
      return;
    const double sr = juce::jmax(1, doc.sampleRate);
    const auto sample = (int64_t) std::llround(seekSlider.getValue() * sr);
    waveform.setPlayheadSample(juce::jlimit<int64_t>(0, doc.totalSamples(), sample));
  };
  addAndMakeVisible(seekSlider);

  addAndMakeVisible(waveform);
  waveform.onSelectionChanged = [this](int64_t a, int64_t b)
  {
    selStart = a;
    selEnd = b;
    updateSelectionLabels();
  };

  removeBtn.setButtonText(cuedeck::u8s(u8"Remover"));
  silenceBtn.setButtonText(cuedeck::u8s(u8"Silenciar"));
  keepBtn.setButtonText(cuedeck::u8s(u8"Manter"));
  gainBtn.setButtonText(cuedeck::u8s(u8"Ganho -6dB"));
  undoBtn.setButtonText("Undo");
  applyBtn.setButtonText(cuedeck::u8s(u8"Aplicar"));
  cancelBtn.setButtonText(cuedeck::u8s(u8"Cancelar"));
  exportBtn.setButtonText(cuedeck::u8s(u8"Exportar WAV"));

  removeBtn.setTooltip(cuedeck::u8s(u8"Remove a região IN–OUT"));
  silenceBtn.setTooltip(cuedeck::u8s(u8"Silencia a região IN–OUT"));
  keepBtn.setTooltip(cuedeck::u8s(u8"Mantém só a região IN–OUT"));
  gainBtn.setTooltip(cuedeck::u8s(u8"Aplica −6 dB na região IN–OUT"));

  for (auto* b : { &removeBtn, &silenceBtn, &keepBtn, &gainBtn,
                   &undoBtn, &applyBtn, &cancelBtn, &exportBtn })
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
    selStart = 0;
    selEnd = doc.totalSamples();
    waveform.setSelection(selStart, selEnd, doc.sampleRate, doc.totalSamples());
    syncSeekFromPlayhead(false);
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
  auto seekRow = area.removeFromBottom(28);
  area.removeFromBottom(8);
  waveform.setBounds(area);

  seekLabel.setBounds(seekRow.removeFromLeft(64));
  seekSlider.setBounds(seekRow);

  const int gap = 6;
  const int n = 8;
  const int w = juce::jmax(64, (buttons.getWidth() - gap * (n - 1)) / n);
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
  titleLabel.setText(cue.number + cuedeck::u8s(u8" — ") + cue.name, juce::dontSendNotification);
  waveform.setMedia(mediaFile);
  waveform.setSelection(selStart, selEnd, doc.sampleRate, doc.totalSamples());
  syncSeekFromPlayhead(false);
  updateSelectionLabels();
  repaint();
}

void AudioEditWindow::Content::pushUndo()
{
  undoStack.push_back(doc);
  if (undoStack.size() > 32)
    undoStack.erase(undoStack.begin());
}

void AudioEditWindow::Content::syncSeekFromPlayhead(bool /*notify*/)
{
  const double dur = juce::jmax(0.001, doc.durationSec());
  suppressSeek = true;
  seekSlider.setRange(0.0, dur, 0.001);
  seekSlider.setValue(0.0, juce::dontSendNotification);
  waveform.setPlayheadSample(0);
  suppressSeek = false;
}

void AudioEditWindow::Content::updateSelectionLabels()
{
  const double sr = juce::jmax(1, doc.sampleRate);
  const double a = (double) selStart / sr;
  const double b = (double) selEnd / sr;
  selectionLabel.setText(
    cuedeck::u8s(u8"IN ") + formatDurationClock(a) + "  ·  "
      + cuedeck::u8s(u8"OUT ") + formatDurationClock(b) + "  ·  "
      + cuedeck::u8s(u8"Δ ") + formatDurationClock(juce::jmax(0.0, b - a)) + "  |  "
      + cuedeck::u8s(u8"Duração: ") + formatDurationClock(doc.durationSec())
      + cuedeck::u8s(u8"  (roda = zoom · só handles IN/OUT)"),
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
  waveform.setSelection(selStart, selEnd, doc.sampleRate, doc.totalSamples());
  syncSeekFromPlayhead(false);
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
  content.setSize(880, 520);
  setContentComponentSize(880, 520);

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

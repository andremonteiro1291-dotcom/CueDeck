#include "ui/views/WaveformRegionWindow.h"
#include "app/Utf8.h"
#include "ui/LookAndFeelTokens.h"
#include "ui/TimeFormat.h"

namespace cuedeck::ui
{
namespace
{
void drawHandle(juce::Graphics& g, float x, float top, float bottom, juce::Colour c, bool isStart)
{
  g.setColour(c.withAlpha(0.95f));
  g.drawLine(x, top, x, bottom, 2.0f);
  juce::Path ear;
  if (isStart)
  {
    ear.startNewSubPath(x, top);
    ear.lineTo(x + 8.0f, top);
    ear.lineTo(x, top + 10.0f);
  }
  else
  {
    ear.startNewSubPath(x, top);
    ear.lineTo(x - 8.0f, top);
    ear.lineTo(x, top + 10.0f);
  }
  ear.closeSubPath();
  g.fillPath(ear);
  g.fillRoundedRectangle(isStart ? x : x - 4.0f, bottom - 8.0f, 4.0f, 8.0f, 1.5f);
}
}

WaveformRegionWindow::Canvas::Canvas()
  : juce::Thread("WaveRegionEnvelope")
{
}

WaveformRegionWindow::Canvas::~Canvas()
{
  generation.fetch_add(1);
  stopThread(2500);
}

void WaveformRegionWindow::Canvas::setMedia(const juce::File& file)
{
  generation.fetch_add(1);
  stopThread(2000);
  {
    const juce::ScopedLock sl(lock);
    mediaFile = file;
    sampleRate = 48000.0;
    lengthInSamples = 0;
    fileDurationSec = 0.0;
    viewStartSec = 0.0;
    viewEndSec = 1.0;
    colMin.clear();
    colMax.clear();
    polyY.clear();
    envelopeReady = false;
    envelopeLoading = false;
    usePolyline = false;
  }

  if (! file.existsAsFile())
  {
    repaint();
    return;
  }

  juce::AudioFormatManager fm;
  fm.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
  if (reader != nullptr && reader->sampleRate > 0.0 && reader->lengthInSamples > 0)
  {
    const juce::ScopedLock sl(lock);
    sampleRate = reader->sampleRate;
    lengthInSamples = reader->lengthInSamples;
    fileDurationSec = (double) lengthInSamples / sampleRate;
    viewStartSec = 0.0;
    viewEndSec = fileDurationSec;
  }
  scheduleEnvelopeRebuild();
  notify();
  repaint();
}

void WaveformRegionWindow::Canvas::setRegion(double s, double e)
{
  startSec = juce::jmax(0.0, s);
  endSec = juce::jmax(0.0, e);
  repaint();
}

void WaveformRegionWindow::Canvas::setPlayheadSec(double sec)
{
  playheadSec = sec;
  repaint();
}

void WaveformRegionWindow::Canvas::zoomToFit()
{
  {
    const juce::ScopedLock sl(lock);
    viewStartSec = 0.0;
    viewEndSec = juce::jmax(0.001, fileDurationSec);
  }
  scheduleEnvelopeRebuild();
  repaint();
}

void WaveformRegionWindow::Canvas::getRegion(double& s, double& e) const
{
  s = startSec;
  e = endSec;
}

double WaveformRegionWindow::Canvas::getDurationSec() const
{
  const juce::ScopedLock sl(lock);
  return fileDurationSec;
}

void WaveformRegionWindow::Canvas::scheduleEnvelopeRebuild()
{
  generation.fetch_add(1);
  {
    const juce::ScopedLock sl(lock);
    envelopeLoading = true;
  }
  stopThread(50);
  if (mediaFile.existsAsFile() && lengthInSamples > 0)
    startThread(juce::Thread::Priority::background);
  repaint();
}

void WaveformRegionWindow::Canvas::run()
{
  const int gen = generation.load();
  juce::File file;
  double sr = 48000.0;
  int64_t total = 0;
  double vs = 0.0, ve = 1.0;
  int width = 1;
  {
    const juce::ScopedLock sl(lock);
    file = mediaFile;
    sr = sampleRate;
    total = lengthInSamples;
    vs = viewStartSec;
    ve = viewEndSec;
    width = juce::jmax(1, (int) waveBounds().getWidth());
  }
  if (! file.existsAsFile() || total <= 0 || sr <= 0.0)
    return;

  juce::AudioFormatManager fm;
  fm.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(file));
  if (reader == nullptr)
    return;

  const double span = juce::jmax(1.0e-6, ve - vs);
  const double samplesPerPixel = (span * sr) / (double) width;
  const int64_t startSample = juce::jlimit<int64_t>(
    0, total, (int64_t) std::llround(vs * sr));
  const int64_t endSample = juce::jlimit<int64_t>(
    startSample + 1, total, (int64_t) std::llround(ve * sr));

  std::vector<float> localMin((size_t) width, 0.0f);
  std::vector<float> localMax((size_t) width, 0.0f);
  std::vector<float> localPoly;
  bool poly = samplesPerPixel < 1.0;

  const int channels = juce::jmin(8, (int) reader->numChannels);

  if (poly)
  {
    // Zoom extremo: uma amostra (ou passo 1) → polyline.
    const int64_t count = endSample - startSample;
    const int maxPts = juce::jmin((int) count, juce::jmax(width * 4, 512));
    const double step = juce::jmax(1.0, (double) count / (double) maxPts);
    localPoly.reserve((size_t) maxPts);
    constexpr int chunk = 4096;
    juce::AudioBuffer<float> buffer(channels, chunk);
    for (double pos = (double) startSample; pos < (double) endSample; pos += step)
    {
      if (threadShouldExit() || generation.load() != gen)
        return;
      const int64_t i0 = (int64_t) pos;
      if (i0 < 0 || i0 >= total)
        continue;
      if (! reader->read(buffer.getArrayOfWritePointers(), channels, i0, 1))
        break;
      float v = buffer.getSample(0, 0);
      for (int ch = 1; ch < channels; ++ch)
      {
        const float s = buffer.getSample(ch, 0);
        v = 0.5f * (v + s);
      }
      localPoly.push_back(juce::jlimit(-1.0f, 1.0f, v));
    }
    // Também preencher colunas min/max a partir da polyline para o fundo.
    for (int col = 0; col < width; ++col)
    {
      const size_t i0 = (size_t) ((double) col / (double) width * (double) localPoly.size());
      const size_t i1 = (size_t) ((double) (col + 1) / (double) width * (double) localPoly.size());
      float lo = 1.0f, hi = -1.0f;
      for (size_t i = i0; i < juce::jmax(i0 + 1, i1) && i < localPoly.size(); ++i)
      {
        lo = juce::jmin(lo, localPoly[i]);
        hi = juce::jmax(hi, localPoly[i]);
      }
      localMin[(size_t) col] = lo;
      localMax[(size_t) col] = hi;
    }
  }
  else
  {
    // Envelope: min/max real por coluna a partir do ficheiro.
    constexpr int chunk = 8192;
    juce::AudioBuffer<float> buffer(channels, chunk);
    for (int col = 0; col < width; ++col)
    {
      if (threadShouldExit() || generation.load() != gen)
        return;
      const int64_t s0 = startSample
                         + (int64_t) (((double) col / (double) width) * (double) (endSample - startSample));
      const int64_t s1 = startSample
                         + (int64_t) (((double) (col + 1) / (double) width) * (double) (endSample - startSample));
      const int64_t a = juce::jlimit<int64_t>(0, total, s0);
      const int64_t b = juce::jlimit<int64_t>(a + 1, total, juce::jmax(s0 + 1, s1));

      float lo = 1.0f, hi = -1.0f;
      bool any = false;
      for (int64_t pos = a; pos < b; )
      {
        if (threadShouldExit() || generation.load() != gen)
          return;
        const int n = (int) juce::jmin<int64_t>((int64_t) chunk, b - pos);
        if (! reader->read(buffer.getArrayOfWritePointers(), channels, pos, n))
          break;
        for (int i = 0; i < n; ++i)
        {
          float sampleLo = buffer.getSample(0, i);
          float sampleHi = sampleLo;
          for (int ch = 1; ch < channels; ++ch)
          {
            const float s = buffer.getSample(ch, i);
            sampleLo = juce::jmin(sampleLo, s);
            sampleHi = juce::jmax(sampleHi, s);
          }
          lo = any ? juce::jmin(lo, sampleLo) : sampleLo;
          hi = any ? juce::jmax(hi, sampleHi) : sampleHi;
          any = true;
        }
        pos += n;
      }
      if (! any)
      {
        lo = 0.0f;
        hi = 0.0f;
      }
      localMin[(size_t) col] = juce::jlimit(-1.0f, 1.0f, lo);
      localMax[(size_t) col] = juce::jlimit(-1.0f, 1.0f, hi);
    }
  }

  if (generation.load() != gen)
    return;
  {
    const juce::ScopedLock sl(lock);
    colMin = std::move(localMin);
    colMax = std::move(localMax);
    polyY = std::move(localPoly);
    usePolyline = poly;
    envelopeWidth = width;
    envelopeViewStart = vs;
    envelopeViewEnd = ve;
    envelopeReady = true;
    envelopeLoading = false;
  }
  juce::MessageManager::callAsync([safe = juce::Component::SafePointer<Canvas>(this)]
  {
    if (safe != nullptr)
      safe->repaint();
  });
}

juce::Rectangle<float> WaveformRegionWindow::Canvas::waveBounds() const
{
  return getLocalBounds().toFloat().reduced(8.0f, 14.0f);
}

double WaveformRegionWindow::Canvas::secondsAtX(float x) const
{
  const auto w = waveBounds();
  const double span = juce::jmax(0.001, viewEndSec - viewStartSec);
  const float t = juce::jlimit(0.0f, 1.0f, (x - w.getX()) / juce::jmax(1.0f, w.getWidth()));
  return viewStartSec + (double) t * span;
}

float WaveformRegionWindow::Canvas::xAtSeconds(double sec) const
{
  const auto w = waveBounds();
  const double span = juce::jmax(0.001, viewEndSec - viewStartSec);
  const float t = (float) juce::jlimit(0.0, 1.0, (sec - viewStartSec) / span);
  return w.getX() + t * w.getWidth();
}

WaveformRegionWindow::Canvas::DragKind WaveformRegionWindow::Canvas::hitTest(float x) const
{
  double duration = 0.0;
  {
    const juce::ScopedLock sl(lock);
    duration = fileDurationSec;
  }
  if (duration <= 0.0)
    return DragKind::none;
  const double end = endSec > 0.0 ? juce::jmin(endSec, duration) : duration;
  const double start = juce::jlimit(0.0, duration, startSec);
  const float x0 = xAtSeconds(start);
  const float x1 = xAtSeconds(end);
  constexpr float kHit = 14.0f;
  const float d0 = std::abs(x - x0);
  const float d1 = std::abs(x - x1);
  if (d0 <= kHit && d0 <= d1)
    return DragKind::start;
  if (d1 <= kHit)
    return DragKind::end;
  return DragKind::none;
}

void WaveformRegionWindow::Canvas::notify()
{
  if (onRegionChanged)
    onRegionChanged();
}

void WaveformRegionWindow::Canvas::resized()
{
  scheduleEnvelopeRebuild();
}

void WaveformRegionWindow::Canvas::paint(juce::Graphics& g)
{
  g.fillAll(tokens::surface);
  g.setColour(tokens::border);
  g.drawRect(getLocalBounds(), 1);

  std::vector<float> mins, maxs, poly;
  double duration = 0.0, vs = 0.0, ve = 1.0;
  bool ready = false, loading = false, polyMode = false;
  {
    const juce::ScopedLock sl(lock);
    mins = colMin;
    maxs = colMax;
    poly = polyY;
    duration = fileDurationSec;
    vs = viewStartSec;
    ve = viewEndSec;
    ready = envelopeReady;
    loading = envelopeLoading;
    polyMode = usePolyline;
  }

  auto wave = waveBounds();
  if (duration <= 0.0 || (! ready && mins.empty()))
  {
    g.setColour(tokens::textSecondary);
    g.drawText(cuedeck::u8s(u8"A carregar onda…"), getLocalBounds(), juce::Justification::centred);
    return;
  }

  const float midY = wave.getCentreY();
  const float halfH = wave.getHeight() * 0.45f;
  const int columns = (int) mins.size();

  g.setColour(tokens::accent.withAlpha(0.92f));
  if (polyMode && poly.size() >= 2)
  {
    juce::Path path;
    for (size_t i = 0; i < poly.size(); ++i)
    {
      const float x = wave.getX()
                      + (float) i / (float) juce::jmax<size_t>(1, poly.size() - 1) * wave.getWidth();
      const float y = midY - poly[i] * halfH;
      if (i == 0)
        path.startNewSubPath(x, y);
      else
        path.lineTo(x, y);
    }
    g.strokePath(path, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved,
                                            juce::PathStrokeType::rounded));
  }
  else if (columns > 0)
  {
    juce::RectangleList<float> bars;
    bars.ensureStorageAllocated(columns);
    const float colW = wave.getWidth() / (float) juce::jmax(1, columns);
    for (int col = 0; col < columns; ++col)
    {
      const float lo = mins[(size_t) col];
      const float hi = maxs[(size_t) col];
      const float x = wave.getX() + (float) col * colW;
      const float y0 = midY - hi * halfH;
      const float y1 = midY - lo * halfH;
      bars.addWithoutMerging(juce::Rectangle<float>(
        x, y0, juce::jmax(1.0f, colW), juce::jmax(1.0f, y1 - y0)));
    }
    g.fillRectList(bars);
  }

  if (loading)
  {
    g.setColour(tokens::textSecondary.withAlpha(0.7f));
    g.setFont(juce::FontOptions(11.0f));
    g.drawText(cuedeck::u8s(u8"A actualizar resolução…"),
               wave.toNearestInt().removeFromTop(18),
               juce::Justification::centredLeft, false);
  }

  const double end = endSec > 0.0 ? juce::jmin(endSec, duration) : duration;
  const double start = juce::jlimit(0.0, duration, startSec);
  const float x0 = xAtSeconds(start);
  const float x1 = xAtSeconds(end);

  g.setColour(tokens::background.withAlpha(0.55f));
  if (x0 > wave.getX())
    g.fillRect(wave.getX(), wave.getY(), x0 - wave.getX(), wave.getHeight());
  if (x1 < wave.getRight())
    g.fillRect(x1, wave.getY(), wave.getRight() - x1, wave.getHeight());

  g.setColour(tokens::accent.withAlpha(0.12f));
  g.fillRect(x0, wave.getY(), juce::jmax(1.0f, x1 - x0), wave.getHeight());

  drawHandle(g, x0, wave.getY(), wave.getBottom(), tokens::accent, true);
  drawHandle(g, x1, wave.getY(), wave.getBottom(), tokens::warning, false);

  g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
  g.setColour(tokens::accent);
  g.drawText("IN", juce::Rectangle<float>(x0 + 5.0f, wave.getY() + 2.0f, 30.0f, 14.0f),
             juce::Justification::centredLeft, false);
  g.setColour(tokens::warning);
  g.drawText("OUT", juce::Rectangle<float>(x1 - 36.0f, wave.getY() + 2.0f, 34.0f, 14.0f),
             juce::Justification::centredRight, false);

  if (playheadSec >= vs && playheadSec <= ve)
  {
    const float xp = xAtSeconds(playheadSec);
    g.setColour(tokens::playing);
    g.drawLine(xp, wave.getY(), xp, wave.getBottom(), 1.5f);
  }
}

void WaveformRegionWindow::Canvas::mouseDown(const juce::MouseEvent& e)
{
  drag = hitTest((float) e.x);
}

void WaveformRegionWindow::Canvas::mouseDrag(const juce::MouseEvent& e)
{
  if (drag == DragKind::none)
    return;
  double duration = 0.0;
  {
    const juce::ScopedLock sl(lock);
    duration = fileDurationSec;
  }
  if (duration <= 0.0)
    return;
  const double t = juce::jlimit(0.0, duration, secondsAtX((float) e.x));
  constexpr double kMinRegion = 0.10;
  double end = endSec > 0.0 ? endSec : duration;
  if (drag == DragKind::start)
    startSec = juce::jlimit(0.0, juce::jmax(0.0, end - kMinRegion), t);
  else
  {
    end = juce::jlimit(startSec + kMinRegion, duration, t);
    endSec = (std::abs(end - duration) < 0.02) ? 0.0 : end;
  }
  notify();
  repaint();
}

void WaveformRegionWindow::Canvas::mouseUp(const juce::MouseEvent&)
{
  drag = DragKind::none;
  notify();
}

void WaveformRegionWindow::Canvas::mouseMove(const juce::MouseEvent& e)
{
  const auto h = hitTest((float) e.x);
  setMouseCursor(h != DragKind::none ? juce::MouseCursor::LeftRightResizeCursor
                                     : juce::MouseCursor::NormalCursor);
}

void WaveformRegionWindow::Canvas::mouseWheelMove(const juce::MouseEvent& e,
                                                   const juce::MouseWheelDetails& wheel)
{
  double duration = 0.0;
  {
    const juce::ScopedLock sl(lock);
    duration = fileDurationSec;
  }
  if (duration <= 0.0)
    return;

  const double centre = secondsAtX((float) e.x);
  double span = juce::jmax(0.02, viewEndSec - viewStartSec);
  // Factor mais agressivo (pesquisa / pedido de zoom útil).
  span *= (wheel.deltaY > 0 ? 0.62 : 1.6);
  span = juce::jlimit(0.02, duration, span);
  viewStartSec = juce::jlimit(0.0, duration - span, centre - span * 0.5);
  viewEndSec = viewStartSec + span;
  scheduleEnvelopeRebuild();
  repaint();
}

WaveformRegionWindow::Content::Content()
{
  using namespace tokens;
  titleHint.setColour(juce::Label::textColourId, textSecondary);
  titleHint.setFont(juce::FontOptions(13.0f));
  titleHint.setText(cuedeck::u8s(
      u8"Arraste só IN e OUT. Roda = zoom (resolução dinâmica). Enquadrar = ficheiro completo."),
                    juce::dontSendNotification);
  addAndMakeVisible(titleHint);

  inOutLabel.setColour(juce::Label::textColourId, text);
  inOutLabel.setFont(juce::FontOptions(13.0f, juce::Font::bold));
  addAndMakeVisible(inOutLabel);

  seekLabel.setText(cuedeck::u8s(u8"Posição"), juce::dontSendNotification);
  seekLabel.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(seekLabel);

  seekSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  seekSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 72, 22);
  seekSlider.setColour(juce::Slider::trackColourId, playing);
  seekSlider.setColour(juce::Slider::thumbColourId, text);
  seekSlider.setColour(juce::Slider::backgroundColourId, surface);
  seekSlider.setColour(juce::Slider::textBoxTextColourId, text);
  seekSlider.setColour(juce::Slider::textBoxBackgroundColourId, background);
  seekSlider.setColour(juce::Slider::textBoxOutlineColourId, border);
  seekSlider.textFromValueFunction = [](double v) { return formatDurationClock(v); };
  seekSlider.valueFromTextFunction = [](const juce::String& t) { return parseDurationClock(t); };
  seekSlider.setTooltip(cuedeck::u8s(u8"Seek — independente de IN/OUT"));
  seekSlider.onValueChange = [this] { syncSeek(true); };
  addAndMakeVisible(seekSlider);

  addAndMakeVisible(canvas);
  canvas.onRegionChanged = [this] { syncLabels(); };

  auto style = [](juce::TextButton& b)
  {
    b.setColour(juce::TextButton::buttonColourId, tokens::surface);
    b.setColour(juce::TextButton::textColourOffId, tokens::text);
  };
  fitBtn.setButtonText(cuedeck::u8s(u8"Enquadrar"));
  fitBtn.setTooltip(cuedeck::u8s(u8"Zoom para caber o ficheiro inteiro na janela"));
  okBtn.setButtonText("OK");
  cancelBtn.setButtonText(cuedeck::u8s(u8"Cancelar"));
  for (auto* b : { &fitBtn, &okBtn, &cancelBtn })
  {
    style(*b);
    addAndMakeVisible(*b);
  }
  fitBtn.onClick = [this] { canvas.zoomToFit(); };
  okBtn.onClick = [this]
  {
    if (onOk)
      onOk();
  };
  cancelBtn.onClick = [this]
  {
    if (onCancel)
      onCancel();
  };
}

void WaveformRegionWindow::Content::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
}

void WaveformRegionWindow::Content::resized()
{
  auto area = getLocalBounds().reduced(14);
  titleHint.setBounds(area.removeFromTop(22));
  area.removeFromTop(6);
  inOutLabel.setBounds(area.removeFromTop(22));
  area.removeFromTop(8);
  auto buttons = area.removeFromBottom(36);
  area.removeFromBottom(10);
  auto seekRow = area.removeFromBottom(28);
  area.removeFromBottom(8);
  canvas.setBounds(area);

  seekLabel.setBounds(seekRow.removeFromLeft(70));
  seekSlider.setBounds(seekRow);

  fitBtn.setBounds(buttons.removeFromLeft(110));
  buttons.removeFromLeft(12);
  cancelBtn.setBounds(buttons.removeFromRight(110));
  buttons.removeFromRight(8);
  okBtn.setBounds(buttons.removeFromRight(90));
}

void WaveformRegionWindow::Content::load(const juce::File& file, double startSec, double endSec)
{
  canvas.setMedia(file);
  canvas.setRegion(startSec, endSec);
  suppressSeek = true;
  seekSlider.setRange(0.0, 1.0, 0.001);
  seekSlider.setValue(0.0, juce::dontSendNotification);
  canvas.setPlayheadSec(0.0);
  suppressSeek = false;
  syncLabels();
}

void WaveformRegionWindow::Content::getRegion(double& startSec, double& endSec) const
{
  canvas.getRegion(startSec, endSec);
}

void WaveformRegionWindow::Content::syncLabels()
{
  double s = 0.0, e = 0.0;
  canvas.getRegion(s, e);
  const auto endText = e > 0.0 ? formatDurationClock(e)
                               : cuedeck::u8s(u8"fim do ficheiro");
  inOutLabel.setText(cuedeck::u8s(u8"IN ") + formatDurationClock(s) + "  ·  "
                       + cuedeck::u8s(u8"OUT ") + endText,
                     juce::dontSendNotification);

  const double dur = canvas.getDurationSec();
  if (dur > 0.0)
  {
    suppressSeek = true;
    const double cur = seekSlider.getValue();
    seekSlider.setRange(0.0, dur, 0.001);
    seekSlider.setValue(juce::jlimit(0.0, dur, cur), juce::dontSendNotification);
    suppressSeek = false;
  }
}

void WaveformRegionWindow::Content::syncSeek(bool fromSlider)
{
  if (suppressSeek || ! fromSlider)
    return;
  canvas.setPlayheadSec(seekSlider.getValue());
}

WaveformRegionWindow::WaveformRegionWindow()
  : juce::DocumentWindow(cuedeck::u8s(u8"Região da cue"),
                         tokens::panel,
                         juce::DocumentWindow::closeButton | juce::DocumentWindow::maximiseButton)
{
  setUsingNativeTitleBar(true);
  setResizable(true, true);
  setContentNonOwned(&content, false);
  content.setSize(960, 520);
  setContentComponentSize(960, 520);

  content.onOk = [this]
  {
    double s = 0.0, e = 0.0;
    content.getRegion(s, e);
    if (onAccepted)
      onAccepted(s, e);
    setVisible(false);
  };
  content.onCancel = [this]
  {
    if (onCancelled)
      onCancelled();
    setVisible(false);
  };
}

WaveformRegionWindow::~WaveformRegionWindow()
{
  clearContentComponent();
}

void WaveformRegionWindow::open(const juce::String& title,
                                const juce::File& mediaFile,
                                double startSec,
                                double endSec)
{
  setName(title.isNotEmpty() ? title : cuedeck::u8s(u8"Região da cue"));
  content.load(mediaFile, startSec, endSec);
  setVisible(true);
  toFront(true);
}

void WaveformRegionWindow::closeButtonPressed()
{
  if (onCancelled)
    onCancelled();
  setVisible(false);
}
}

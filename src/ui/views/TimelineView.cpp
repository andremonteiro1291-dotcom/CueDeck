#include "ui/views/TimelineView.h"

#include "ui/LookAndFeelTokens.h"

#include <cmath>

namespace cuedeck::ui
{
juce::Font TimelineView::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

TimelineView::TimelineView()
{
  buildDemoTracks();
}

void TimelineView::buildDemoTracks()
{
  tracks.clear();

  Track music;
  music.name = "Música";
  music.routeLabel = "Main L/R";
  music.accent = juce::Colour(0xff39bfd0);
  music.clips = {
    { "Abertura.wav", 2.0, 28.0, true },
    { "Tema Principal.wav", 28.0, 55.0, false }
  };

  Track voice;
  voice.name = "Voz";
  voice.routeLabel = "Vozes";
  voice.accent = juce::Colour(0xff54c78a);
  voice.clips = {
    { "Narração 01.wav", 18.0, 22.0, false },
    { "Entrada Atores.wav", 55.0, 30.0, false }
  };

  Track ambience;
  ambience.name = "Ambientes";
  ambience.routeLabel = "Ambiente";
  ambience.accent = juce::Colour(0xffa78bfa);
  ambience.clips = {
    { "Sala.wav", 0.0, 70.0, false },
    { "Exterior.wav", 80.0, 40.0, false }
  };

  Track fx;
  fx.name = "Efeitos";
  fx.routeLabel = "FX";
  fx.accent = juce::Colour(0xffe6b45d);
  fx.clips = {
    { "Impacto.wav", 40.0, 6.0, false },
    { "Whoosh.wav", 95.0, 8.0, false }
  };

  tracks.push_back(std::move(music));
  tracks.push_back(std::move(voice));
  tracks.push_back(std::move(ambience));
  tracks.push_back(std::move(fx));
}

void TimelineView::refresh(double timeSec)
{
  playheadSec = juce::jlimit(0.0, visibleDurationSec, timeSec);
  repaint();
}

void TimelineView::resized()
{
  auto area = getLocalBounds().reduced(10);
  toolsBounds = area.removeFromTop(28);
  area.removeFromTop(4);
  rulerBounds = area.removeFromTop(24);
  area.removeFromTop(4);
  editorBounds = area.removeFromBottom(juce::jmax(90, area.getHeight() / 4));
  area.removeFromBottom(6);
  tracksBounds = area;
  headerWidth = juce::jlimit(140, 200, getWidth() / 5);
}

float TimelineView::timeToX(double sec, juce::Rectangle<int> lane) const
{
  const double t = juce::jlimit(0.0, visibleDurationSec, sec);
  return (float) lane.getX() + (float) (t / visibleDurationSec) * (float) lane.getWidth();
}

void TimelineView::paint(juce::Graphics& g)
{
  using namespace tokens;

  g.fillAll(background);
  g.setColour(panel);
  g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f);
  g.setColour(border);
  g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f, 1.0f);

  paintTools(g);
  paintRuler(g);
  paintTracks(g);
  paintEditor(g);
}

void TimelineView::paintTools(juce::Graphics& g) const
{
  using namespace tokens;

  g.setColour(text);
  g.setFont(segoe(13.0f, juce::Font::bold));
  g.drawText("Timeline", toolsBounds.withTrimmedLeft(4), juce::Justification::centredLeft);

  auto toolsArea = toolsBounds;
  toolsArea.removeFromLeft(100);
  auto tools = toolsArea.removeFromLeft(160);
  const juce::StringArray icons { "↖", "✂", "✋", "+", "−" };
  for (const auto& icon : icons)
  {
    auto cell = tools.removeFromLeft(28).reduced(2);
    g.setColour(surface);
    g.fillRoundedRectangle(cell.toFloat(), 4.0f);
    g.setColour(textSecondary);
    g.setFont(segoe(12.0f));
    g.drawText(icon, cell, juce::Justification::centred);
  }
}

void TimelineView::paintRuler(juce::Graphics& g) const
{
  using namespace tokens;

  auto lane = rulerBounds.withTrimmedLeft(headerWidth);
  g.setColour(surface);
  g.fillRoundedRectangle(rulerBounds.toFloat(), 4.0f);

  g.setColour(textSecondary);
  g.setFont(segoe(10.0f));

  for (int sec = 0; sec <= (int) visibleDurationSec; sec += 30)
  {
    const float x = timeToX((double) sec, lane);
    g.setColour(border);
    g.drawVerticalLine((int) x, (float) rulerBounds.getY() + 4.0f, (float) rulerBounds.getBottom() - 2.0f);

    const int m = sec / 60;
    const int s = sec % 60;
    g.setColour(textSecondary);
    g.drawText(juce::String::formatted("%02d:%02d", m, s),
               (int) x + 4, rulerBounds.getY(), 48, rulerBounds.getHeight(),
               juce::Justification::centredLeft);
  }

  const float playX = timeToX(playheadSec, lane);
  g.setColour(accent);
  g.drawVerticalLine((int) playX, (float) rulerBounds.getY(), (float) rulerBounds.getBottom());
}

void TimelineView::paintTracks(juce::Graphics& g) const
{
  using namespace tokens;

  if (tracksBounds.isEmpty() || tracks.empty())
    return;

  const int trackH = juce::jmax(48, tracksBounds.getHeight() / (int) tracks.size());
  auto area = tracksBounds;

  for (const auto& track : tracks)
  {
    auto row = area.removeFromTop(trackH).reduced(0, 2);
    auto header = row.removeFromLeft(headerWidth);
    auto lane = row;

    g.setColour(surface);
    g.fillRoundedRectangle(header.toFloat(), 6.0f);
    g.setColour(border);
    g.drawRoundedRectangle(header.toFloat(), 6.0f, 1.0f);

    auto accentStrip = header.removeFromLeft(4);
    g.setColour(track.accent);
    g.fillRoundedRectangle(accentStrip.toFloat().reduced(0, 4), 2.0f);

    auto head = header.reduced(8, 4);
    g.setColour(text);
    g.setFont(segoe(12.0f, juce::Font::bold));
    g.drawText(track.name, head.removeFromTop(16), juce::Justification::centredLeft);

    auto controls = head;
    auto mute = controls.removeFromLeft(22).reduced(0, 2);
    g.setColour(track.muted ? danger : surface.brighter(0.1f));
    g.fillRoundedRectangle(mute.toFloat(), 3.0f);
    g.setColour(textSecondary);
    g.setFont(segoe(10.0f, juce::Font::bold));
    g.drawText("M", mute, juce::Justification::centred);

    controls.removeFromLeft(4);
    auto slider = controls.removeFromLeft(56).reduced(0, 6);
    g.setColour(border);
    g.fillRoundedRectangle(slider.toFloat(), 3.0f);
    g.setColour(track.accent);
    g.fillRoundedRectangle(slider.withWidth((int) (slider.getWidth() * track.level)).toFloat(), 3.0f);
    g.setColour(text);
    g.fillEllipse((float) slider.getX() + (float) slider.getWidth() * track.level - 4.0f,
                  slider.getCentreY() - 4.0f, 8.0f, 8.0f);

    controls.removeFromLeft(4);
    g.setColour(textSecondary);
    g.setFont(segoe(10.0f));
    g.drawText(track.routeLabel, controls, juce::Justification::centredLeft);

    g.setColour(background.brighter(0.04f));
    g.fillRoundedRectangle(lane.toFloat(), 4.0f);

    for (size_t i = 0; i < track.clips.size(); ++i)
    {
      const auto& clip = track.clips[i];
      const float x0 = timeToX(clip.startSec, lane);
      const float x1 = timeToX(clip.startSec + clip.durationSec, lane);
      auto clipR = juce::Rectangle<float>(x0, (float) lane.getY() + 6.0f,
                                          juce::jmax(8.0f, x1 - x0),
                                          (float) lane.getHeight() - 12.0f);

      g.setColour(track.accent.withAlpha(0.85f));
      g.fillRoundedRectangle(clipR, 5.0f);
      g.setColour(track.accent.brighter(0.2f));
      g.drawRoundedRectangle(clipR, 5.0f, 1.0f);

      paintWaveformStub(g, clipR.reduced(4.0f, 10.0f), track.accent.brighter(0.35f));

      g.setColour(background);
      g.setFont(segoe(10.0f, juce::Font::bold));
      g.drawText(clip.name, clipR.reduced(6.0f, 2.0f), juce::Justification::centredLeft, true);

      if (clip.crossfadeWithNext && i + 1 < track.clips.size())
      {
        const float mid = x1;
        g.setColour(text.withAlpha(0.7f));
        g.drawLine(mid - 8.0f, clipR.getY() + 4.0f, mid + 8.0f, clipR.getBottom() - 4.0f, 1.2f);
        g.drawLine(mid - 8.0f, clipR.getBottom() - 4.0f, mid + 8.0f, clipR.getY() + 4.0f, 1.2f);
      }
    }

    const float playX = timeToX(playheadSec, lane);
    g.setColour(accent);
    g.drawVerticalLine((int) playX, (float) lane.getY(), (float) lane.getBottom());
  }
}

void TimelineView::paintEditor(juce::Graphics& g) const
{
  using namespace tokens;

  if (editorBounds.isEmpty())
    return;

  g.setColour(surface);
  g.fillRoundedRectangle(editorBounds.toFloat(), 8.0f);
  g.setColour(border);
  g.drawRoundedRectangle(editorBounds.toFloat(), 8.0f, 1.0f);

  auto area = editorBounds.reduced(10);
  g.setColour(text);
  g.setFont(segoe(12.0f, juce::Font::bold));
  g.drawText("Editor de áudio — Abertura.wav", area.removeFromTop(18),
             juce::Justification::centredLeft);

  auto toolbar = area.removeFromTop(24);
  const juce::StringArray actions { "Cortar", "Dividir", "Silêncio", "Normalizar", "Exportar" };
  for (const auto& action : actions)
  {
    auto cell = toolbar.removeFromLeft(78).reduced(2, 2);
    g.setColour(panel);
    g.fillRoundedRectangle(cell.toFloat(), 4.0f);
    g.setColour(textSecondary);
    g.setFont(segoe(10.0f));
    g.drawText(action, cell, juce::Justification::centred);
  }

  area.removeFromTop(6);
  auto side = area.removeFromRight(120);
  auto wave = area;

  g.setColour(background);
  g.fillRoundedRectangle(wave.toFloat(), 6.0f);
  paintWaveformStub(g, wave.toFloat().reduced(8.0f, 10.0f), accent);

  // Seleção e fades visuais.
  auto selection = wave.reduced(wave.getWidth() / 5, 8);
  g.setColour(accent.withAlpha(0.18f));
  g.fillRect(selection);
  g.setColour(text);
  g.fillEllipse((float) selection.getX() - 4.0f, selection.getCentreY() - 4.0f, 8.0f, 8.0f);
  g.fillEllipse((float) selection.getRight() - 4.0f, selection.getCentreY() - 4.0f, 8.0f, 8.0f);

  g.setColour(textSecondary);
  g.setFont(segoe(10.0f));
  const juce::StringArray fields { "Início  00:02.0", "Fim  00:30.0", "Ganho  0.0 dB",
                                   "Fade-in  0.5 s", "Fade-out  1.0 s" };
  for (const auto& field : fields)
  {
    auto row = side.removeFromTop(18);
    g.drawText(field, row, juce::Justification::centredLeft);
  }

  auto preview = side.removeFromTop(28).reduced(0, 2);
  g.setColour(accent);
  g.fillRoundedRectangle(preview.toFloat(), 5.0f);
  g.setColour(background);
  g.setFont(segoe(11.0f, juce::Font::bold));
  g.drawText("Preview", preview, juce::Justification::centred);
}

void TimelineView::paintWaveformStub(juce::Graphics& g, juce::Rectangle<float> area,
                                     juce::Colour colour) const
{
  if (area.getWidth() < 4.0f || area.getHeight() < 4.0f)
    return;

  juce::Path path;
  const float mid = area.getCentreY();
  const int steps = juce::jmax(8, (int) (area.getWidth() / 3.0f));
  path.startNewSubPath(area.getX(), mid);

  for (int i = 0; i <= steps; ++i)
  {
    const float t = (float) i / (float) steps;
    const float x = area.getX() + t * area.getWidth();
    const float amp = std::sin(t * 18.0f) * 0.35f + std::sin(t * 47.0f) * 0.2f;
    const float y = mid - amp * area.getHeight();
    path.lineTo(x, y);
  }

  for (int i = steps; i >= 0; --i)
  {
    const float t = (float) i / (float) steps;
    const float x = area.getX() + t * area.getWidth();
    const float amp = std::sin(t * 18.0f) * 0.35f + std::sin(t * 47.0f) * 0.2f;
    const float y = mid + amp * area.getHeight();
    path.lineTo(x, y);
  }

  path.closeSubPath();
  g.setColour(colour.withAlpha(0.55f));
  g.fillPath(path);
}
}

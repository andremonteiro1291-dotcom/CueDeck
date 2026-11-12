#include "ui/views/TimelineView.h"
#include "app/Utf8.h"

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
  setWantsKeyboardFocus(true);
  loadFromDocument();
}

void TimelineView::loadFromDocument()
{
  document = cuedeck::media::EditDocument::makeDemo();
  visibleDurationSec = document.durationSec();

  const auto& clips = document.getClips();
  if (! clips.empty())
    selectedClipId = clips.front().id;
}

void TimelineView::refresh(double timeSec, bool followClock)
{
  if (followClock)
    playheadSec = juce::jlimit(0.0, visibleDurationSec, timeSec);
  repaint();
}

void TimelineView::setShowLockedHint(bool locked)
{
  if (lockedHint == locked)
    return;
  lockedHint = locked;
  repaint(toolsBounds);
}

void TimelineView::setDocument(const cuedeck::media::EditDocument& next)
{
  const auto previousId = selectedClipId;
  document = next;
  visibleDurationSec = juce::jmax(1.0, document.durationSec());
  playheadSec = juce::jlimit(0.0, visibleDurationSec, playheadSec);
  if (document.findClip(previousId) != nullptr)
    selectedClipId = previousId;
  else if (! document.getClips().empty())
    selectedClipId = document.getClips().front().id;
  else
    selectedClipId.clear();
  repaint();
}

void TimelineView::splitSelectedClip()
{
  const auto* clip = selectedClip();
  if (clip == nullptr || ! onSplitClip)
    return;

  const double sr = (double) juce::jmax(1, document.sampleRate());
  const double start = clip->startSec(sr);
  const double end = clip->endSec(sr);
  if (playheadSec <= start + 0.02 || playheadSec >= end - 0.02)
    return;

  if (onSplitClip(clip->id, playheadSec))
    repaint();
}

void TimelineView::resized()
{
  auto area = getLocalBounds().reduced(10);
  toolsBounds = area.removeFromTop(28);
  area.removeFromTop(4);
  rulerBounds = area.removeFromTop(24);
  area.removeFromTop(4);
  editorBounds = area.removeFromBottom(juce::jmax(148, area.getHeight() / 3));
  area.removeFromBottom(6);
  tracksBounds = area;
  headerWidth = juce::jlimit(140, 200, getWidth() / 5);
}

juce::String TimelineView::getTooltip()
{
  const auto pos = getMouseXYRelative();
  if (editorActionBounds(0).contains(pos) || editorActionBounds(1).contains(pos))
  {
    if (lockedHint)
      return cuedeck::u8s(u8"Dividir bloqueado em Espetáculo");
    return cuedeck::u8s(
        u8"Dividir no playhead — corte não destrutivo (S). Cortar/Silêncio/Normalizar/Exportar ainda não neste marco.");
  }
  if (toolsBounds.contains(pos))
  {
    if (lockedHint)
      return cuedeck::u8s(u8"Timeline em Espetáculo — edição/corte bloqueados");
    return cuedeck::u8s(
        u8"Ferramentas: só ✂ Dividir no playhead está activo neste marco (S). As outras são só UI.");
  }
  return {};
}

void TimelineView::mouseDown(const juce::MouseEvent& e)
{
  grabKeyboardFocus();

  if (editorActionBounds(0).contains(e.getPosition())
      || editorActionBounds(1).contains(e.getPosition()))
  {
    splitSelectedClip();
    return;
  }

  // Ferramentas: o ícone de corte também divide no playhead.
  if (toolsBounds.contains(e.getPosition()))
  {
    auto toolsArea = toolsBounds;
    toolsArea.removeFromLeft(lockedHint ? 260 : 100);
    auto tools = toolsArea.removeFromLeft(160);
    for (int i = 0; i < 5; ++i)
    {
      auto cell = tools.removeFromLeft(28).reduced(2);
      if (cell.contains(e.getPosition()))
      {
        selectedTool = i;
        repaint(toolsBounds);
        if (i == 1)
          splitSelectedClip();
        return;
      }
    }
  }

  // Selecção de clip na faixa.
  auto rulerLane = rulerBounds.withTrimmedLeft(headerWidth);
  if (rulerLane.contains(e.getPosition()))
  {
    playheadSec = juce::jlimit(0.0, visibleDurationSec, xToTime(e.position.x, rulerLane));
    repaint();
    return;
  }

  if (! tracksBounds.contains(e.getPosition()) || document.getTracks().empty())
    return;

  const int trackH = juce::jmax(48, tracksBounds.getHeight() / (int) document.getTracks().size());
  auto area = tracksBounds;
  const double sr = (double) document.sampleRate();

  for (const auto& track : document.getTracks())
  {
    auto row = area.removeFromTop(trackH).reduced(0, 2);
    row.removeFromLeft(headerWidth);
    auto lane = row;

    for (const auto& clip : document.clipsForTrack(track.id))
    {
      const float x0 = timeToX(clip.startSec(sr), lane);
      const float x1 = timeToX(clip.endSec(sr), lane);
      auto clipR = juce::Rectangle<float>(x0, (float) lane.getY() + 6.0f,
                                          juce::jmax(8.0f, x1 - x0),
                                          (float) lane.getHeight() - 12.0f);
      if (clipR.contains(e.position))
      {
        selectedClipId = clip.id;
        playheadSec = juce::jlimit(clip.startSec(sr), clip.endSec(sr),
                                   xToTime(e.position.x, lane));
        repaint();
        return;
      }
    }

    if (lane.contains(e.getPosition()))
    {
      playheadSec = juce::jlimit(0.0, visibleDurationSec, xToTime(e.position.x, lane));
      repaint();
      return;
    }
  }
}

bool TimelineView::keyPressed(const juce::KeyPress& key)
{
  const auto character = juce::CharacterFunctions::toLowerCase(key.getTextCharacter());
  if (character == 's')
  {
    splitSelectedClip();
    return true;
  }
  return false;
}

float TimelineView::timeToX(double sec, juce::Rectangle<int> lane) const
{
  const double span = juce::jmax(0.001, visibleDurationSec);
  const double t = juce::jlimit(0.0, span, sec);
  return (float) lane.getX() + (float) (t / span) * (float) lane.getWidth();
}

double TimelineView::xToTime(float x, juce::Rectangle<int> lane) const
{
  if (lane.getWidth() <= 0)
    return 0.0;
  const double rel = juce::jlimit(0.0, 1.0,
                                  (double) (x - (float) lane.getX()) / (double) lane.getWidth());
  return rel * visibleDurationSec;
}

juce::Rectangle<int> TimelineView::editorActionBounds(int index) const
{
  // Só o botão «Dividir» (index 1 histórico) permanece clicável — agora na posição 0.
  if (index != 1 && index != 0)
    return {};
  auto area = editorBounds.reduced(10);
  area.removeFromTop(18);
  area.removeFromTop(16);
  auto toolbar = area.removeFromTop(24);
  return toolbar.removeFromLeft(78).reduced(2, 2);
}

juce::String TimelineView::formatTimecode(double sec) const
{
  const double clamped = juce::jmax(0.0, sec);
  const int totalTenths = (int) std::llround(clamped * 10.0);
  const int m = totalTenths / 600;
  const int s = (totalTenths / 10) % 60;
  const int t = totalTenths % 10;
  return juce::String::formatted("%02d:%02d.%d", m, s, t);
}

const cuedeck::media::ClipRegion* TimelineView::selectedClip() const noexcept
{
  return document.findClip(selectedClipId);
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
  g.drawText(lockedHint
               ? cuedeck::u8s(u8"Timeline (Espetáculo — edição bloqueada)")
               : juce::String("Timeline"),
             toolsBounds.withTrimmedLeft(4), juce::Justification::centredLeft);

  auto toolsArea = toolsBounds;
  toolsArea.removeFromLeft(lockedHint ? 260 : 100);
  auto tools = toolsArea.removeFromLeft(160);
  const juce::StringArray icons { cuedeck::u8s(u8"↖"), cuedeck::u8s(u8"✂"), cuedeck::u8s(u8"✋"), "+", cuedeck::u8s(u8"−") };
  for (int i = 0; i < icons.size(); ++i)
  {
    auto cell = tools.removeFromLeft(28).reduced(2);
    g.setColour(i == selectedTool ? accent.withAlpha(0.35f) : surface);
    g.fillRoundedRectangle(cell.toFloat(), 4.0f);
    g.setColour(i == selectedTool ? accent : textSecondary);
    g.setFont(segoe(12.0f));
    g.drawText(icons[i], cell, juce::Justification::centred);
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

  const int step = visibleDurationSec > 90.0 ? 30 : 10;
  for (int sec = 0; sec <= (int) visibleDurationSec; sec += step)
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

  const auto& tracks = document.getTracks();
  if (tracksBounds.isEmpty() || tracks.empty())
    return;

  const int trackH = juce::jmax(48, tracksBounds.getHeight() / (int) tracks.size());
  auto area = tracksBounds;
  const double sr = (double) document.sampleRate();

  for (const auto& track : tracks)
  {
    auto row = area.removeFromTop(trackH).reduced(0, 2);
    auto header = row.removeFromLeft(headerWidth);
    auto lane = row;
    const auto accentColour = fromHex(track.accentHex);

    g.setColour(surface);
    g.fillRoundedRectangle(header.toFloat(), 6.0f);
    g.setColour(border);
    g.drawRoundedRectangle(header.toFloat(), 6.0f, 1.0f);

    auto accentStrip = header.removeFromLeft(4);
    g.setColour(accentColour);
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
    g.setColour(accentColour);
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

    for (const auto& clip : document.clipsForTrack(track.id))
    {
      const float x0 = timeToX(clip.startSec(sr), lane);
      const float x1 = timeToX(clip.endSec(sr), lane);
      auto clipR = juce::Rectangle<float>(x0, (float) lane.getY() + 6.0f,
                                          juce::jmax(8.0f, x1 - x0),
                                          (float) lane.getHeight() - 12.0f);
      const bool selected = clip.id == selectedClipId;

      g.setColour(accentColour.withAlpha(selected ? 0.95f : 0.82f));
      g.fillRoundedRectangle(clipR, 5.0f);
      g.setColour(selected ? text : accentColour.brighter(0.2f));
      g.drawRoundedRectangle(clipR, 5.0f, selected ? 1.6f : 1.0f);

      paintWaveformStub(g, clipR.reduced(4.0f, 10.0f), accentColour.brighter(0.35f));
      paintFadeHints(g, clipR, clip, accentColour);

      g.setColour(background);
      g.setFont(segoe(10.0f, juce::Font::bold));
      g.drawText(clip.displayName(), clipR.reduced(6.0f, 2.0f),
                 juce::Justification::centredLeft, true);
    }

    const float playX = timeToX(playheadSec, lane);
    g.setColour(accent);
    g.drawVerticalLine((int) playX, (float) lane.getY(), (float) lane.getBottom());
  }
}

void TimelineView::paintFadeHints(juce::Graphics& g, juce::Rectangle<float> clipR,
                                  const cuedeck::media::ClipRegion& clip,
                                  juce::Colour) const
{
  using namespace tokens;

  const double sr = (double) document.sampleRate();
  const double len = clip.lengthSec(sr);
  if (len <= 0.0 || clipR.getWidth() < 12.0f)
    return;

  const float fadeInW = (float) (clip.fadeInSec(sr) / len) * clipR.getWidth();
  const float fadeOutW = (float) (clip.fadeOutSec(sr) / len) * clipR.getWidth();

  if (fadeInW > 1.0f)
  {
    juce::Path p;
    p.startNewSubPath(clipR.getX(), clipR.getBottom());
    p.lineTo(clipR.getX() + fadeInW, clipR.getY() + 2.0f);
    p.lineTo(clipR.getX() + fadeInW, clipR.getBottom());
    p.closeSubPath();
    g.setColour(text.withAlpha(0.18f));
    g.fillPath(p);
  }

  if (fadeOutW > 1.0f)
  {
    juce::Path p;
    p.startNewSubPath(clipR.getRight(), clipR.getBottom());
    p.lineTo(clipR.getRight() - fadeOutW, clipR.getY() + 2.0f);
    p.lineTo(clipR.getRight() - fadeOutW, clipR.getBottom());
    p.closeSubPath();
    g.setColour(text.withAlpha(0.18f));
    g.fillPath(p);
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
  const auto* clip = selectedClip();
  const juce::String title = clip != nullptr
    ? (cuedeck::u8s(u8"Editor de áudio — ") + clip->displayName())
    : cuedeck::u8s(u8"Editor de áudio — (nenhum clip)");

  g.setColour(text);
  g.setFont(segoe(12.0f, juce::Font::bold));
  g.drawText(title, area.removeFromTop(18), juce::Justification::centredLeft);

  g.setColour(textSecondary);
  g.setFont(segoe(11.0f));
  g.drawText(cuedeck::u8s(u8"Corte não destrutivo — o ficheiro original não muda."),
             area.removeFromTop(16),
             juce::Justification::centredLeft,
             true);

  auto toolbar = area.removeFromTop(24);
  // Neste marco só «Dividir» tem acção (playhead). Os outros nomes não são botões activos.
  {
    auto cell = toolbar.removeFromLeft(78).reduced(2, 2);
    g.setColour(accent.withAlpha(0.35f));
    g.fillRoundedRectangle(cell.toFloat(), 4.0f);
    g.setColour(text);
    g.setFont(segoe(10.0f, juce::Font::bold));
    g.drawText("Dividir", cell, juce::Justification::centred);
  }
  g.setColour(textSecondary);
  g.setFont(segoe(10.0f));
  g.drawText(cuedeck::u8s(u8"Cortar / Silêncio / Normalizar / Exportar — ainda não neste marco"),
             toolbar.reduced(6, 0),
             juce::Justification::centredLeft,
             true);

  area.removeFromTop(6);
  auto side = area.removeFromRight(120);
  auto wave = area;

  g.setColour(background);
  g.fillRoundedRectangle(wave.toFloat(), 6.0f);
  paintWaveformStub(g, wave.toFloat().reduced(8.0f, 10.0f), accent);
  g.setColour(textSecondary);
  g.setFont(segoe(9.0f));
  g.drawText(cuedeck::u8s(u8"Forma de onda ilustrativa — não peaks do ficheiro"),
             wave.reduced(10, 6).removeFromBottom(14),
             juce::Justification::centredLeft,
             true);

  if (clip != nullptr)
  {
    const double sr = (double) document.sampleRate();
    const float inFrac = (float) juce::jlimit(0.0, 0.45, clip->fadeInSec(sr)
                                              / juce::jmax(0.001, clip->lengthSec(sr)));
    const float outFrac = (float) juce::jlimit(0.0, 0.45, clip->fadeOutSec(sr)
                                               / juce::jmax(0.001, clip->lengthSec(sr)));
    auto selection = wave.reduced((int) (wave.getWidth() * inFrac), 8);
    selection.removeFromRight((int) (wave.getWidth() * outFrac));
    g.setColour(accent.withAlpha(0.18f));
    g.fillRect(selection);
    g.setColour(text);
    g.fillEllipse((float) selection.getX() - 4.0f, selection.getCentreY() - 4.0f, 8.0f, 8.0f);
    g.fillEllipse((float) selection.getRight() - 4.0f, selection.getCentreY() - 4.0f, 8.0f, 8.0f);

    g.setColour(textSecondary);
    g.setFont(segoe(10.0f));
    const juce::StringArray fields {
      cuedeck::u8s(u8"Início  ") + formatTimecode(clip->startSec(sr)),
      "Fim  " + formatTimecode(clip->endSec(sr)),
      "Ganho  " + juce::String(clip->gainDb, 1) + " dB",
      "Fade-in  " + juce::String(clip->fadeInSec(sr), 2) + " s",
      "Fade-out  " + juce::String(clip->fadeOutSec(sr), 2) + " s"
    };
    for (const auto& field : fields)
    {
      auto row = side.removeFromTop(18);
      g.drawText(field, row, juce::Justification::centredLeft);
    }
  }
  else
  {
    g.setColour(textSecondary);
    g.setFont(segoe(10.0f));
    g.drawText("Seleccione um clip na timeline.", side.removeFromTop(36),
               juce::Justification::topLeft, true);
  }

  auto preview = side.removeFromTop(36).reduced(0, 2);
  g.setColour(textSecondary);
  g.setFont(segoe(10.0f));
  g.drawText(cuedeck::u8s(u8"Pré-escuta ainda não ligada ao motor."),
             preview, juce::Justification::topLeft, true);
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

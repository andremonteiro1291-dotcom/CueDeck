#include "media/EditDocument.h"
#include "app/Utf8.h"

#include <juce_data_structures/juce_data_structures.h>

#include <algorithm>
#include <cmath>

namespace cuedeck::media
{
namespace
{
ClipRegion makeClip(const juce::String& id,
                    const juce::String& assetPath,
                    const juce::String& trackId,
                    double startSec,
                    double lengthSec,
                    double sampleRate,
                    double gainDb,
                    double fadeInSec,
                    double fadeOutSec)
{
  ClipRegion c;
  c.id = id;
  c.assetPath = assetPath;
  c.trackId = trackId;
  c.startSample = samplesFromSeconds(startSec, sampleRate);
  c.lengthSamples = samplesFromSeconds(lengthSec, sampleRate);
  c.gainDb = gainDb;
  c.fadeInSamples = samplesFromSeconds(fadeInSec, sampleRate);
  c.fadeOutSamples = samplesFromSeconds(fadeOutSec, sampleRate);
  c.sourceOffsetSamples = 0;
  return c;
}
}

EditDocument EditDocument::makeDemo()
{
  EditDocument doc;
  doc.sampleRateHz = 48000;
  const double sr = (double) doc.sampleRateHz;

  EditTrack music;
  music.id = "track.music";
  music.name = cuedeck::u8s(u8"Música");
  music.routeLabel = "Main L/R";
  music.accentHex = "39BFD0";
  music.level = 0.82f;

  EditTrack voice;
  voice.id = "track.voice";
  voice.name = "Voz";
  voice.routeLabel = "Vozes";
  voice.accentHex = "54C78A";
  voice.level = 0.78f;

  EditTrack ambience;
  ambience.id = "track.ambience";
  ambience.name = "Ambientes";
  ambience.routeLabel = "Ambiente";
  ambience.accentHex = "A78BFA";
  ambience.level = 0.65f;

  EditTrack fx;
  fx.id = "track.fx";
  fx.name = "Efeitos";
  fx.routeLabel = "FX";
  fx.accentHex = "E6B45D";
  fx.level = 0.7f;

  doc.tracks = { std::move(music), std::move(voice),
                 std::move(ambience), std::move(fx) };

  // Durações alinhadas com assets/demo gerados (Generate-DemoWavs.ps1).
  doc.clips = {
    makeClip("clip.abertura", "assets/demo/abertura.wav", "track.music",
             2.0, 6.0, sr, -1.0, 0.5, 1.0),
    makeClip("clip.tema_principal", "assets/demo/tema_principal.wav", "track.music",
             12.0, 10.0, sr, 0.0, 0.3, 1.5),
    makeClip("clip.tema_a", "assets/demo/tema_a.wav", "track.music",
             28.0, 5.0, sr, -0.5, 0.2, 0.8),
    makeClip("clip.tema_b", "assets/demo/tema_b.wav", "track.music",
             36.0, 5.0, sr, -0.5, 0.2, 0.8),

    makeClip("clip.voz", "assets/demo/voz_apresentacao.wav", "track.voice",
             8.0, 4.0, sr, -3.0, 0.1, 0.4),
    makeClip("clip.cena_entrada", "assets/demo/cena_entrada.wav", "track.voice",
             18.0, 5.0, sr, 0.0, 0.15, 0.5),
    makeClip("clip.saida_cena", "assets/demo/saida_cena.wav", "track.voice",
             42.0, 4.0, sr, -2.0, 0.2, 1.0),

    makeClip("clip.ambiente_sala", "assets/demo/ambiente_sala.wav", "track.ambience",
             0.0, 8.0, sr, -2.0, 1.0, 1.5),
    makeClip("clip.chuva", "assets/demo/chuva.wav", "track.ambience",
             16.0, 6.0, sr, -4.0, 1.2, 1.5),
    makeClip("clip.vento", "assets/demo/vento.wav", "track.ambience",
             32.0, 5.0, sr, -5.0, 1.0, 1.2),

    makeClip("clip.hit", "assets/demo/hit.wav", "track.fx",
             14.0, 0.25, sr, 0.0, 0.0, 0.05),
    makeClip("clip.stinger", "assets/demo/stinger.wav", "track.fx",
             24.0, 1.2, sr, -1.0, 0.0, 0.2),
    makeClip("clip.transicao", "assets/demo/transicao.wav", "track.fx",
             34.0, 2.0, sr, -1.5, 0.05, 0.3),
    makeClip("clip.aplauso", "assets/demo/aplauso.wav", "track.fx",
             48.0, 3.5, sr, -1.0, 0.1, 0.8)
  };

  return doc;
}

void EditDocument::setSampleRate(int hz) noexcept
{
  sampleRateHz = juce::jmax(1, hz);
}

double EditDocument::durationSec() const noexcept
{
  double end = 0.0;
  const double sr = (double) sampleRateHz;
  for (const auto& c : clips)
    end = juce::jmax(end, c.endSec(sr));
  // Margem mínima para régua/playhead (como a vista anterior ~150 s).
  return juce::jmax(60.0, end + 12.0);
}

std::vector<ClipRegion> EditDocument::clipsForTrack(const juce::String& trackId) const
{
  std::vector<ClipRegion> out;
  for (const auto& c : clips)
    if (c.trackId == trackId)
      out.push_back(c);
  return out;
}

const ClipRegion* EditDocument::findClip(const juce::String& clipId) const noexcept
{
  for (const auto& c : clips)
    if (c.id == clipId)
      return &c;
  return nullptr;
}

const EditTrack* EditDocument::findTrack(const juce::String& trackId) const noexcept
{
  for (const auto& t : tracks)
    if (t.id == trackId)
      return &t;
  return nullptr;
}

void EditDocument::setTracks(std::vector<EditTrack> next)
{
  tracks = std::move(next);
}

void EditDocument::setClips(std::vector<ClipRegion> next)
{
  clips = std::move(next);
}

void EditDocument::setEditMode(const juce::String& next)
{
  if (next.equalsIgnoreCase("ripple"))
    mode = "ripple";
  else
    mode = "overwrite";
}

namespace
{
void clampFades(ClipRegion& clip)
{
  if (clip.fadeInSamples < 0)
    clip.fadeInSamples = 0;
  if (clip.fadeOutSamples < 0)
    clip.fadeOutSamples = 0;
  if (clip.fadeInSamples > clip.lengthSamples)
    clip.fadeInSamples = clip.lengthSamples;
  if (clip.fadeOutSamples > clip.lengthSamples)
    clip.fadeOutSamples = clip.lengthSamples;
}
}

bool EditDocument::splitClip(const juce::String& clipId, double atSec)
{
  const auto index = std::find_if(clips.begin(), clips.end(),
                                  [&](const ClipRegion& c) { return c.id == clipId; });
  if (index == clips.end() || ! std::isfinite(atSec))
    return false;

  const double sr = (double) juce::jmax(1, sampleRateHz);
  const auto splitAt = samplesFromSeconds(atSec, sr);
  auto left = *index;
  if (splitAt <= left.startSample)
    return false;
  const auto leftLen = splitAt - left.startSample;
  if (leftLen <= 0 || leftLen >= left.lengthSamples)
    return false;

  ClipRegion right = left;
  right.id = left.id + "." + juce::Uuid().toDashedString();
  right.startSample = splitAt;
  right.lengthSamples = left.lengthSamples - leftLen;
  right.sourceOffsetSamples = left.sourceOffsetSamples + leftLen;
  right.fadeInSamples = 0;
  clampFades(right);

  left.lengthSamples = leftLen;
  left.fadeOutSamples = 0;
  clampFades(left);
  *index = left;
  clips.insert(std::next(index), std::move(right));
  return true;
}

bool EditDocument::rippleDelete(const juce::String& clipId)
{
  const auto index = std::find_if(clips.begin(), clips.end(),
                                  [&](const ClipRegion& c) { return c.id == clipId; });
  if (index == clips.end())
    return false;

  const auto trackId = index->trackId;
  const auto start = index->startSample;
  const auto length = index->lengthSamples;
  clips.erase(index);
  for (auto& clip : clips)
  {
    if (clip.trackId == trackId && clip.startSample >= start)
      clip.startSample = juce::jmax((juce::int64) 0, clip.startSample - length);
  }
  return true;
}

bool EditDocument::trimClip(const juce::String& clipId, double newStartSec, double newLengthSec)
{
  if (! std::isfinite(newStartSec) || ! std::isfinite(newLengthSec) || newLengthSec <= 0.0 || newStartSec < 0.0)
    return false;

  const auto index = std::find_if(clips.begin(), clips.end(),
                                  [&](const ClipRegion& c) { return c.id == clipId; });
  if (index == clips.end())
    return false;

  const double sr = (double) juce::jmax(1, sampleRateHz);
  const auto start = samplesFromSeconds(newStartSec, sr);
  const auto length = samplesFromSeconds(newLengthSec, sr);
  if (length <= 0)
    return false;
  index->startSample = start;
  index->lengthSamples = length;
  clampFades(*index);
  return true;
}

juce::var EditDocument::toVar() const
{
  auto* editor = new juce::DynamicObject();
  editor->setProperty("sampleRate", sampleRateHz);
  editor->setProperty("editMode", mode);

  juce::Array<juce::var> trackVars;
  for (const auto& track : tracks)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("id", track.id);
    o->setProperty("name", track.name);
    o->setProperty("routeLabel", track.routeLabel);
    o->setProperty("accentHex", track.accentHex);
    o->setProperty("muted", track.muted);
    o->setProperty("level", track.level);
    trackVars.add(juce::var(o));
  }
  editor->setProperty("tracks", juce::var(trackVars));

  juce::Array<juce::var> clipVars;
  for (const auto& clip : clips)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("id", clip.id);
    o->setProperty("assetPath", clip.assetPath);
    o->setProperty("trackId", clip.trackId);
    o->setProperty("startSample", clip.startSample);
    o->setProperty("lengthSamples", clip.lengthSamples);
    o->setProperty("sourceOffsetSamples", clip.sourceOffsetSamples);
    o->setProperty("gainDb", clip.gainDb);
    o->setProperty("fadeInSamples", clip.fadeInSamples);
    o->setProperty("fadeOutSamples", clip.fadeOutSamples);
    clipVars.add(juce::var(o));
  }
  editor->setProperty("clips", juce::var(clipVars));
  return juce::var(editor);
}

bool EditDocument::applyVar(const juce::var& editor)
{
  if (! editor.isObject())
    return false;

  EditDocument next;
  next.sampleRateHz = juce::jmax(1, (int) editor.getProperty("sampleRate", sampleRateHz));
  next.setEditMode(editor.getProperty("editMode", "overwrite").toString());

  if (auto* trackVars = editor["tracks"].getArray())
  {
    for (const auto& item : *trackVars)
    {
      EditTrack track;
      track.id = item["id"].toString();
      track.name = item["name"].toString();
      track.routeLabel = item.getProperty("routeLabel", "").toString();
      track.accentHex = item.getProperty("accentHex", "39BFD0").toString();
      track.muted = (bool) item.getProperty("muted", false);
      track.level = (float) item.getProperty("level", 0.75);
      if (track.id.isNotEmpty())
        next.tracks.push_back(std::move(track));
    }
  }

  if (auto* clipVars = editor["clips"].getArray())
  {
    for (const auto& item : *clipVars)
    {
      ClipRegion clip;
      clip.id = item["id"].toString();
      clip.assetPath = item.getProperty("assetPath", "").toString();
      clip.trackId = item.getProperty("trackId", "").toString();
      clip.startSample = (juce::int64) (double) item.getProperty("startSample", 0.0);
      clip.lengthSamples = (juce::int64) (double) item.getProperty("lengthSamples", 0.0);
      clip.sourceOffsetSamples = (juce::int64) (double) item.getProperty("sourceOffsetSamples", 0.0);
      clip.gainDb = (double) item.getProperty("gainDb", 0.0);
      clip.fadeInSamples = (juce::int64) (double) item.getProperty("fadeInSamples", 0.0);
      clip.fadeOutSamples = (juce::int64) (double) item.getProperty("fadeOutSamples", 0.0);
      if (clip.id.isNotEmpty())
        next.clips.push_back(std::move(clip));
    }
  }

  *this = std::move(next);
  return true;
}
}

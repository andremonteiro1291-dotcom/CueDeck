#include "audio/AudioEditModel.h"
#include "app/Utf8.h"

#include <algorithm>

namespace cuedeck::audio
{
namespace
{
struct Slice
{
  EditSegment seg;
  int64_t outStart = 0;
};

std::vector<Slice> flatten(const AudioEditDocument& doc)
{
  std::vector<Slice> out;
  int64_t pos = 0;
  for (const auto& s : doc.segments)
  {
    const auto len = s.outputLengthSamples();
    if (len <= 0)
      continue;
    out.push_back({ s, pos });
    pos += len;
  }
  return out;
}

EditSegment subSource(const EditSegment& s, int64_t localStart, int64_t localEnd)
{
  EditSegment n = s;
  if (s.kind == "silence")
  {
    n.silenceSamples = juce::jmax<int64_t>(0, localEnd - localStart);
    return n;
  }
  n.sourceStartSample = s.sourceStartSample + localStart;
  n.sourceEndSample = s.sourceStartSample + localEnd;
  return n;
}
}

bool AudioEditOps::deleteRange(AudioEditDocument& doc, int64_t start, int64_t end)
{
  if (end <= start)
    return false;
  const auto flat = flatten(doc);
  if (flat.empty())
    return false;

  std::vector<EditSegment> next;
  for (const auto& sl : flat)
  {
    const auto len = sl.seg.outputLengthSamples();
    const int64_t a = sl.outStart;
    const int64_t b = sl.outStart + len;
    if (b <= start || a >= end)
    {
      next.push_back(sl.seg);
      continue;
    }
    if (a < start)
      next.push_back(subSource(sl.seg, 0, start - a));
    if (b > end)
      next.push_back(subSource(sl.seg, end - a, len));
  }
  if (next.empty())
    return false;
  doc.segments = std::move(next);
  ++doc.revision;
  return true;
}

bool AudioEditOps::silenceRange(AudioEditDocument& doc, int64_t start, int64_t end)
{
  if (end <= start)
    return false;
  const auto flat = flatten(doc);
  if (flat.empty())
    return false;

  std::vector<EditSegment> next;
  bool touched = false;
  for (const auto& sl : flat)
  {
    const auto len = sl.seg.outputLengthSamples();
    const int64_t a = sl.outStart;
    const int64_t b = sl.outStart + len;
    if (b <= start || a >= end)
    {
      next.push_back(sl.seg);
      continue;
    }
    touched = true;
    if (a < start)
      next.push_back(subSource(sl.seg, 0, start - a));
    {
      EditSegment sil;
      sil.kind = "silence";
      sil.silenceSamples = juce::jmin(b, end) - juce::jmax(a, start);
      next.push_back(sil);
    }
    if (b > end)
      next.push_back(subSource(sl.seg, end - a, len));
  }
  if (! touched)
    return false;
  doc.segments = std::move(next);
  ++doc.revision;
  return true;
}

bool AudioEditOps::keepRange(AudioEditDocument& doc, int64_t start, int64_t end)
{
  if (end <= start)
    return false;
  const auto total = doc.totalSamples();
  if (start < 0 || end > total)
    return false;
  if (start == 0 && end == total)
    return ! doc.segments.empty();

  // Cortar o fim primeiro (posições 0..end inalteradas), depois o início.
  if (end < total && ! deleteRange(doc, end, total))
    return false;
  if (start > 0 && ! deleteRange(doc, 0, start))
    return false;
  return ! doc.segments.empty();
}

bool AudioEditOps::applyGainDb(AudioEditDocument& doc, int64_t start, int64_t end, double deltaDb)
{
  if (end <= start || doc.sampleRate <= 0)
    return false;
  const double t0 = (double) start / (double) doc.sampleRate;
  const double t1 = (double) end / (double) doc.sampleRate;
  const double mid = 0.5 * (t0 + t1);

  // Inserir / actualizar pontos nas fronteiras e no meio.
  auto upsert = [&](double t, double addDb)
  {
    for (auto& p : doc.gainPoints)
    {
      if (std::abs(p.timeSec - t) < 1.0e-6)
      {
        p.gainDb += addDb;
        return;
      }
    }
    doc.gainPoints.push_back({ t, addDb });
  };
  upsert(t0, 0.0);
  upsert(mid, deltaDb);
  upsert(t1, 0.0);
  std::sort(doc.gainPoints.begin(), doc.gainPoints.end(),
            [](const GainPoint& a, const GainPoint& b) { return a.timeSec < b.timeSec; });
  ++doc.revision;
  return true;
}

juce::var AudioEditOps::toVar(const AudioEditDocument& doc)
{
  auto* root = new juce::DynamicObject();
  root->setProperty("sampleRate", doc.sampleRate);
  root->setProperty("numChannels", doc.numChannels);
  root->setProperty("revision", doc.revision);

  juce::Array<juce::var> segs;
  for (const auto& s : doc.segments)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("kind", s.kind);
    o->setProperty("sourceStartSample", (int) s.sourceStartSample);
    o->setProperty("sourceEndSample", (int) s.sourceEndSample);
    o->setProperty("silenceSamples", (int) s.silenceSamples);
    segs.add(juce::var(o));
  }
  root->setProperty("segments", segs);

  juce::Array<juce::var> gains;
  for (const auto& g : doc.gainPoints)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("timeSec", g.timeSec);
    o->setProperty("gainDb", g.gainDb);
    gains.add(juce::var(o));
  }
  root->setProperty("gainPoints", gains);
  return juce::var(root);
}

bool AudioEditOps::fromVar(const juce::var& v, AudioEditDocument& doc, juce::String& error)
{
  auto* root = v.getDynamicObject();
  if (root == nullptr)
  {
    error = cuedeck::u8s(u8"audioEdit inválido.");
    return false;
  }
  doc = {};
  doc.sampleRate = juce::jmax(1, (int) root->getProperty("sampleRate"));
  doc.numChannels = juce::jmax(1, (int) root->getProperty("numChannels"));
  doc.revision = (int) root->getProperty("revision");

  if (auto* arr = root->getProperty("segments").getArray())
  {
    for (const auto& item : *arr)
    {
      auto* o = item.getDynamicObject();
      if (o == nullptr)
        continue;
      EditSegment s;
      s.kind = o->getProperty("kind").toString();
      s.sourceStartSample = (int64_t) (int) o->getProperty("sourceStartSample");
      s.sourceEndSample = (int64_t) (int) o->getProperty("sourceEndSample");
      s.silenceSamples = (int64_t) (int) o->getProperty("silenceSamples");
      doc.segments.push_back(s);
    }
  }
  if (auto* arr = root->getProperty("gainPoints").getArray())
  {
    for (const auto& item : *arr)
    {
      auto* o = item.getDynamicObject();
      if (o == nullptr)
        continue;
      GainPoint g;
      g.timeSec = (double) o->getProperty("timeSec");
      g.gainDb = (double) o->getProperty("gainDb");
      doc.gainPoints.push_back(g);
    }
  }
  return true;
}
}

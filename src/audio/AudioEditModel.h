#pragma once

#include <juce_core/juce_core.h>

#include <cmath>
#include <vector>

namespace cuedeck::audio
{
/** Ponto de envelope na linha temporal editada (segundos desde o início editado). */
struct GainPoint
{
  double timeSec = 0.0;
  double gainDb = 0.0;
};

/**
 * Segmento da timeline editada.
 * kind "source": amostra [sourceStartSample, sourceEndSample) da origem.
 * kind "silence": duração em amostras de silêncio.
 */
struct EditSegment
{
  juce::String kind { "source" };
  int64_t sourceStartSample = 0;
  int64_t sourceEndSample = 0;
  int64_t silenceSamples = 0;

  int64_t outputLengthSamples() const noexcept
  {
    if (kind == "silence")
      return juce::jmax<int64_t>(0, silenceSamples);
    return juce::jmax<int64_t>(0, sourceEndSample - sourceStartSample);
  }
};

/** Edição não destrutiva por cue: segmentos + envelope. */
struct AudioEditDocument
{
  int sampleRate = 48000;
  int numChannels = 2;
  std::vector<EditSegment> segments;
  std::vector<GainPoint> gainPoints;
  int revision = 0;

  bool isEmpty() const noexcept { return segments.empty(); }

  int64_t totalSamples() const noexcept
  {
    int64_t n = 0;
    for (const auto& s : segments)
      n += s.outputLengthSamples();
    return n;
  }

  double durationSec() const noexcept
  {
    if (sampleRate <= 0)
      return 0.0;
    return (double) totalSamples() / (double) sampleRate;
  }

  /** Projecto antigo: uma região start/end em segundos → um segmento source. */
  static AudioEditDocument fromLegacyRegion(double startSec,
                                            double endSec,
                                            double fileLengthSec,
                                            int sampleRateIn,
                                            int channels)
  {
    AudioEditDocument doc;
    doc.sampleRate = juce::jmax(1, sampleRateIn);
    doc.numChannels = juce::jmax(1, channels);
    const double start = juce::jmax(0.0, startSec);
    double end = endSec;
    if (end <= start)
      end = juce::jmax(start, fileLengthSec);
    EditSegment seg;
    seg.kind = "source";
    seg.sourceStartSample = (int64_t) std::llround(start * (double) doc.sampleRate);
    seg.sourceEndSample = (int64_t) std::llround(end * (double) doc.sampleRate);
    if (seg.sourceEndSample > seg.sourceStartSample)
      doc.segments.push_back(seg);
    return doc;
  }
};

/** Operações sobre a timeline editada (amostras). */
class AudioEditOps
{
public:
  /** Remove [start,end) e junta as pontas (reduz duração). */
  static bool deleteRange(AudioEditDocument& doc, int64_t start, int64_t end);
  /** Substitui [start,end) por silêncio (mantém duração). */
  static bool silenceRange(AudioEditDocument& doc, int64_t start, int64_t end);
  /** Mantém apenas [start,end). */
  static bool keepRange(AudioEditDocument& doc, int64_t start, int64_t end);
  /** Aplica ganho relativo em dB à selecção (ponto de envelope no meio; ou escala). */
  static bool applyGainDb(AudioEditDocument& doc, int64_t start, int64_t end, double deltaDb);

  static juce::var toVar(const AudioEditDocument& doc);
  static bool fromVar(const juce::var& v, AudioEditDocument& doc, juce::String& error);
};
}

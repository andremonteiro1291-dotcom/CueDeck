#include "audio/AudioEditCache.h"
#include "app/Utf8.h"

#include <climits>
#include <cmath>
#include <vector>

namespace cuedeck::audio
{
namespace
{
double gainAtTime(const AudioEditDocument& doc, double timeSec)
{
  if (doc.gainPoints.empty())
    return 1.0;
  if (doc.gainPoints.size() == 1)
    return std::pow(10.0, doc.gainPoints.front().gainDb / 20.0);

  const auto& pts = doc.gainPoints;
  if (timeSec <= pts.front().timeSec)
    return std::pow(10.0, pts.front().gainDb / 20.0);
  if (timeSec >= pts.back().timeSec)
    return std::pow(10.0, pts.back().gainDb / 20.0);

  for (size_t i = 1; i < pts.size(); ++i)
  {
    if (timeSec <= pts[i].timeSec)
    {
      const double t0 = pts[i - 1].timeSec;
      const double t1 = pts[i].timeSec;
      const double g0 = pts[i - 1].gainDb;
      const double g1 = pts[i].gainDb;
      const double a = (t1 > t0) ? (timeSec - t0) / (t1 - t0) : 0.0;
      const double db = g0 + a * (g1 - g0);
      return std::pow(10.0, db / 20.0);
    }
  }
  return 1.0;
}
}

juce::File AudioEditCache::makeTempWavPath(const juce::String& cueId, int revision)
{
  auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
               .getChildFile("CueDeck")
               .getChildFile("audio_edit_cache");
  dir.createDirectory();
  const auto safeId = cueId.isNotEmpty() ? cueId : juce::String("cue");
  return dir.getChildFile("edit_" + safeId + "_r" + juce::String(revision) + ".wav");
}

bool AudioEditCache::renderToWav(const RenderRequest& request, juce::String& error)
{
  if (! request.sourceFile.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro de origem em falta.");
    return false;
  }
  if (request.document.isEmpty())
  {
    error = cuedeck::u8s(u8"Edição vazia.");
    return false;
  }

  juce::AudioFormatManager formats;
  formats.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(request.sourceFile));
  if (reader == nullptr)
  {
    error = cuedeck::u8s(u8"Não foi possível ler a origem.");
    return false;
  }

  const int channels = juce::jmax(1, (int) reader->numChannels);
  const int sr = juce::jmax(1, request.document.sampleRate > 0
                                   ? request.document.sampleRate
                                   : (int) reader->sampleRate);
  const int64_t total = request.document.totalSamples();
  if (total <= 0)
  {
    error = cuedeck::u8s(u8"Duração editada inválida.");
    return false;
  }

  juce::AudioBuffer<float> out(channels, (int) juce::jmin<int64_t>(total, (int64_t) INT_MAX));
  out.clear();

  int64_t writePos = 0;
  for (const auto& seg : request.document.segments)
  {
    const int64_t len = seg.outputLengthSamples();
    if (len <= 0)
      continue;
    const int chunk = (int) juce::jmin<int64_t>(len, (int64_t) (out.getNumSamples() - writePos));
    if (chunk <= 0)
      break;

    if (seg.kind == "silence")
    {
      // já limpo
    }
    else
    {
      juce::AudioBuffer<float> tmp(channels, chunk);
      tmp.clear();
      reader->read(&tmp, 0, chunk, seg.sourceStartSample, true, true);
      for (int ch = 0; ch < channels; ++ch)
        out.copyFrom(ch, (int) writePos, tmp, ch, 0, chunk);
    }
    writePos += chunk;
  }

  for (int i = 0; i < out.getNumSamples(); ++i)
  {
    const double t = (double) i / (double) sr;
    const float g = (float) gainAtTime(request.document, t);
    for (int ch = 0; ch < channels; ++ch)
      out.setSample(ch, i, out.getSample(ch, i) * g);
  }

  request.outputFile.getParentDirectory().createDirectory();
  auto tmp = request.outputFile.getSiblingFile(request.outputFile.getFileNameWithoutExtension()
                                               + ".part.wav");
  if (auto stream = tmp.createOutputStream())
  {
    juce::WavAudioFormat wav;
    const int bits = (request.bitsPerSample == 24 || request.bitsPerSample == 16
                      || request.bitsPerSample == 32)
                         ? request.bitsPerSample
                         : 24;
    std::unique_ptr<juce::AudioFormatWriter> writer(
      wav.createWriterFor(stream.get(), (double) sr, (unsigned int) channels, bits, {}, 0));
    if (writer == nullptr)
    {
      error = cuedeck::u8s(u8"Não foi possível criar writer WAV.");
      return false;
    }
    stream.release();
    if (! writer->writeFromAudioSampleBuffer(out, 0, out.getNumSamples()))
    {
      error = cuedeck::u8s(u8"Falha a escrever amostras.");
      return false;
    }
    writer.reset();
    if (! tmp.moveFileTo(request.outputFile))
    {
      if (request.outputFile.existsAsFile())
        request.outputFile.deleteFile();
      if (! tmp.moveFileTo(request.outputFile))
      {
        error = cuedeck::u8s(u8"Falha a finalizar o WAV.");
        return false;
      }
    }
    return true;
  }

  error = cuedeck::u8s(u8"Não foi possível criar o ficheiro de saída.");
  return false;
}
}

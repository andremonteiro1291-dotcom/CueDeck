#include "audio/LoudnessEstimate.h"
#include "app/Utf8.h"

#include <ebur128.h>

#include <cmath>
#include <vector>

namespace cuedeck::audio
{
bool estimateLoudnessOffline(const juce::File& audioFile,
                             LoudnessEstimateResult& out,
                             juce::String& error,
                             double startSec,
                             double endSec)
{
  out = {};
  juce::AudioFormatManager fm;
  fm.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(audioFile));
  if (reader == nullptr)
  {
    error = cuedeck::u8s(u8"Não foi possível ler o áudio.");
    return false;
  }

  const double sr = reader->sampleRate > 0.0 ? reader->sampleRate : 48000.0;
  const int channels = juce::jmax(1, (int) reader->numChannels);
  const int64_t total = reader->lengthInSamples;
  int64_t begin = (int64_t) std::llround(juce::jmax(0.0, startSec) * sr);
  int64_t finish = total;
  if (endSec > startSec + 1.0e-6)
    finish = (int64_t) std::llround(endSec * sr);
  begin = juce::jlimit<int64_t>(0, total, begin);
  finish = juce::jlimit<int64_t>(begin, total, finish);
  if (finish <= begin)
  {
    error = cuedeck::u8s(u8"Região vazia — nada a analisar.");
    return false;
  }

  ebur128_state* state = ebur128_init(
    (unsigned) channels,
    (unsigned long) std::llround(sr),
    EBUR128_MODE_I | EBUR128_MODE_S | EBUR128_MODE_TRUE_PEAK);
  if (state == nullptr)
  {
    error = cuedeck::u8s(u8"Falha ao iniciar libebur128.");
    return false;
  }

  constexpr int chunkFrames = 4096;
  juce::AudioBuffer<float> planar(channels, chunkFrames);
  std::vector<float> interleaved((size_t) channels * (size_t) chunkFrames);

  int64_t pos = begin;
  while (pos < finish)
  {
    const int n = (int) juce::jmin<int64_t>((int64_t) chunkFrames, finish - pos);
    planar.clear();
    if (! reader->read(&planar, 0, n, pos, true, true))
    {
      ebur128_destroy(&state);
      error = cuedeck::u8s(u8"Erro ao ler amostras para análise.");
      return false;
    }
    for (int i = 0; i < n; ++i)
      for (int ch = 0; ch < channels; ++ch)
        interleaved[(size_t) i * (size_t) channels + (size_t) ch] = planar.getSample(ch, i);

    if (ebur128_add_frames_float(state, interleaved.data(), (size_t) n) != EBUR128_SUCCESS)
    {
      ebur128_destroy(&state);
      error = cuedeck::u8s(u8"libebur128 rejeitou as amostras.");
      return false;
    }
    pos += n;
  }

  double integrated = -70.0;
  if (ebur128_loudness_global(state, &integrated) != EBUR128_SUCCESS
      || ! std::isfinite(integrated))
  {
    ebur128_destroy(&state);
    error = cuedeck::u8s(u8"Não foi possível obter LUFS integrado.");
    return false;
  }

  double shortTerm = integrated;
  ebur128_loudness_shortterm(state, &shortTerm);

  double maxTp = 0.0;
  for (unsigned ch = 0; ch < (unsigned) channels; ++ch)
  {
    double tp = 0.0;
    if (ebur128_true_peak(state, ch, &tp) == EBUR128_SUCCESS && tp > maxTp)
      maxTp = tp;
  }
  ebur128_destroy(&state);

  out.integratedLufsApprox = integrated;
  out.shortTermLufsApprox = std::isfinite(shortTerm) ? shortTerm : integrated;
  out.truePeakDbApprox = (maxTp > 1.0e-12)
                           ? (20.0 * std::log10(maxTp))
                           : -70.0;
  out.ok = true;
  return true;
}

double gainDbToReachTargetLufs(double currentLufsApprox, double targetLufs)
{
  // Positivo = aumentar (ficheiro baixo); negativo = reduzir (ficheiro alto).
  return targetLufs - currentLufsApprox;
}
}

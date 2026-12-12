#include "audio/LoudnessEstimate.h"
#include "app/Utf8.h"

#include <cmath>

namespace cuedeck::audio
{
bool estimateLoudnessOffline(const juce::File& audioFile,
                             LoudnessEstimateResult& out,
                             juce::String& error)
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

  const int channels = (int) reader->numChannels;
  const int chunk = 8192;
  juce::AudioBuffer<float> buf(juce::jmax(1, channels), chunk);
  double sumSq = 0.0;
  int64_t count = 0;
  float peak = 0.0f;

  int64_t pos = 0;
  const int64_t total = reader->lengthInSamples;
  while (pos < total)
  {
    const int n = (int) juce::jmin<int64_t>((int64_t) chunk, total - pos);
    buf.clear();
    reader->read(&buf, 0, n, pos, true, true);
    for (int ch = 0; ch < buf.getNumChannels(); ++ch)
    {
      const float* d = buf.getReadPointer(ch);
      for (int i = 0; i < n; ++i)
      {
        const float x = d[i];
        sumSq += (double) x * (double) x;
        peak = juce::jmax(peak, std::abs(x));
        ++count;
      }
    }
    pos += n;
  }

  if (count <= 0)
  {
    error = cuedeck::u8s(u8"Ficheiro sem amostras.");
    return false;
  }

  const double rms = std::sqrt(sumSq / (double) count);
  // Mapeamento grosseiro RMS → LUFS-like (apenas estimativa de UI).
  out.integratedLufsApprox = (rms > 1.0e-12) ? (20.0 * std::log10(rms) - 0.691) : -70.0;
  out.truePeakDbApprox = (peak > 1.0e-12f) ? (double) (20.0f * std::log10(peak)) : -70.0;
  out.ok = true;
  return true;
}

double gainDbToReachTargetLufs(double currentLufsApprox, double targetLufs)
{
  return targetLufs - currentLufsApprox;
}
}

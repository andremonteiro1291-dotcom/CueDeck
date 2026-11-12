#include "audio/OfflineRenderer.h"
#include "app/Utf8.h"

#include <algorithm>
#include <cmath>

namespace cuedeck::audio
{
bool renderSineBuffer(juce::AudioBuffer<float>& buffer,
                      double frequencyHz,
                      int sampleRate,
                      float gainLinear)
{
  if (sampleRate <= 0 || buffer.getNumSamples() <= 0)
    return false;

  const double twoPiF = juce::MathConstants<double>::twoPi * frequencyHz / (double) sampleRate;
  for (int i = 0; i < buffer.getNumSamples(); ++i)
  {
    const float s = (float) (std::sin(twoPiF * (double) i) * (double) gainLinear);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
      buffer.setSample(ch, i, s);
  }
  return true;
}

bool renderSineWav(const juce::File& outputFile,
                   double frequencyHz,
                   double durationSec,
                   int sampleRate,
                   juce::String& error)
{
  if (durationSec <= 0.0 || sampleRate <= 0)
  {
    error = cuedeck::u8s(u8"Parâmetros inválidos.");
    return false;
  }

  const int numSamples = (int) std::llround(durationSec * (double) sampleRate);
  juce::AudioBuffer<float> buffer(2, numSamples);
  if (! renderSineBuffer(buffer, frequencyHz, sampleRate, 0.2f))
  {
    error = "Falha ao gerar sine.";
    return false;
  }

  outputFile.getParentDirectory().createDirectory();
  if (auto outStream = outputFile.createOutputStream())
  {
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(
      wav.createWriterFor(outStream.get(), (double) sampleRate, 2, 16, {}, 0));
    if (writer == nullptr)
    {
      error = cuedeck::u8s(u8"Não foi possível criar writer WAV.");
      return false;
    }
    outStream.release();
    if (! writer->writeFromAudioSampleBuffer(buffer, 0, numSamples))
    {
      error = "Falha a escrever amostras.";
      return false;
    }
    return true;
  }

  error = cuedeck::u8s(u8"Não foi possível criar o ficheiro.");
  return false;
}

bool analyseWav(const juce::File& inputFile, OfflineRenderResult& out, juce::String& error)
{
  juce::AudioFormatManager fm;
  fm.registerBasicFormats();
  std::unique_ptr<juce::AudioFormatReader> reader(fm.createReaderFor(inputFile));
  if (reader == nullptr)
  {
    error = "Leitura WAV falhou.";
    return false;
  }

  const int channels = (int) reader->numChannels;
  const int total = (int) reader->lengthInSamples;
  juce::AudioBuffer<float> buffer(channels, total);
  if (! reader->read(&buffer, 0, total, 0, true, true))
  {
    error = "read() falhou.";
    return false;
  }

  double peak = 0.0;
  double sumSq = 0.0;
  for (int ch = 0; ch < channels; ++ch)
  {
    const float* d = buffer.getReadPointer(ch);
    for (int i = 0; i < total; ++i)
    {
      peak = std::max(peak, (double) std::abs(d[i]));
      sumSq += (double) d[i] * (double) d[i];
    }
  }

  out.peak = peak;
  out.sumSquares = sumSq;
  out.numSamples = total;
  out.numChannels = channels;
  return true;
}
}

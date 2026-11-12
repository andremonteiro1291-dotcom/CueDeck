#include "audio/OfflineRenderer.h"

#include <iostream>

int main()
{
  const auto outFile = juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo/sine_440.wav");
  juce::String error;
  if (! cuedeck::audio::renderSineWav(outFile, 440.0, 1.0, 48000, error))
  {
    std::cerr << "renderSineWav falhou: " << error << "\n";
    return 1;
  }

  cuedeck::audio::OfflineRenderResult result;
  if (! cuedeck::audio::analyseWav(outFile, result, error))
  {
    std::cerr << "analyseWav falhou: " << error << "\n";
    return 1;
  }

  if (result.numChannels != 2 || result.numSamples != 48000)
  {
    std::cerr << "Dimensões inesperadas\n";
    return 1;
  }

  if (result.peak < 0.15 || result.peak > 0.25)
  {
    std::cerr << "Peak fora da faixa esperada (~0.2): " << result.peak << "\n";
    return 1;
  }

  // Validação de ganho em buffer
  juce::AudioBuffer<float> buf(2, 480);
  if (! cuedeck::audio::renderSineBuffer(buf, 440.0, 48000, 0.5f))
    return 1;
  float peak = 0.0f;
  for (int i = 0; i < buf.getNumSamples(); ++i)
    peak = juce::jmax(peak, std::abs(buf.getSample(0, i)));
  if (peak < 0.45f || peak > 0.55f)
  {
    std::cerr << "Ganho buffer incorrecto: " << peak << "\n";
    return 1;
  }

  std::cout << "offline_render_ok peak=" << result.peak << "\n";
  return 0;
}

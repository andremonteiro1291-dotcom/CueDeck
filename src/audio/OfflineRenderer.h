#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::audio
{
struct OfflineRenderResult
{
  double peak = 0.0;
  double sumSquares = 0.0;
  int numSamples = 0;
  int numChannels = 0;
};

/** Renderiza um sine PCM estéreo em memória (fixture determinística). */
bool renderSineWav(const juce::File& outputFile,
                   double frequencyHz,
                   double durationSec,
                   int sampleRate,
                   juce::String& error);

/** Lê um WAV e calcula peak/energia — teste offline sem device. */
bool analyseWav(const juce::File& inputFile, OfflineRenderResult& out, juce::String& error);

/** Gera buffer sine e valida ganho (sem I/O de device). */
bool renderSineBuffer(juce::AudioBuffer<float>& buffer,
                      double frequencyHz,
                      int sampleRate,
                      float gainLinear);
}

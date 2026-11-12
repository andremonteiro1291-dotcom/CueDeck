#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace cuedeck::plugins
{
/** Processador interno de prova (não é um .vst3 de terceiros). */
class DemoGainProcessor final : public juce::AudioProcessor
{
public:
  DemoGainProcessor();

  const juce::String getName() const override { return "CueDeck Demo Gain"; }
  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override {}
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

  juce::AudioProcessorEditor* createEditor() override;
  bool hasEditor() const override { return true; }

  bool acceptsMidi() const override { return false; }
  bool producesMidi() const override { return false; }
  bool isMidiEffect() const override { return false; }
  double getTailLengthSeconds() const override { return 0.0; }

  int getNumPrograms() override { return 1; }
  int getCurrentProgram() override { return 0; }
  void setCurrentProgram(int) override {}
  const juce::String getProgramName(int) override { return {}; }
  void changeProgramName(int, const juce::String&) override {}

  void getStateInformation(juce::MemoryBlock& destData) override;
  void setStateInformation(const void* data, int sizeInBytes) override;

  void setGainDb(float db) { gainDb = db; }
  float getGainDb() const noexcept { return gainDb; }

private:
  float gainDb = 0.0f;
  double currentSampleRate = 48000.0;
};

class DemoGainEditor final : public juce::AudioProcessorEditor
{
public:
  explicit DemoGainEditor(DemoGainProcessor& p);
  void paint(juce::Graphics& g) override;
  void resized() override;

private:
  DemoGainProcessor& processor;
  juce::Slider gainSlider;
  juce::Label title;
};
}

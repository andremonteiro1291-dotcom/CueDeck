#include "plugins/DemoGainProcessor.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

#include <cmath>

namespace cuedeck::plugins
{
DemoGainProcessor::DemoGainProcessor()
  : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo())
                                    .withOutput("Out", juce::AudioChannelSet::stereo()))
{
}

void DemoGainProcessor::prepareToPlay(double sampleRate, int)
{
  currentSampleRate = sampleRate;
}

void DemoGainProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
  const float g = std::pow(10.0f, gainDb / 20.0f);
  buffer.applyGain(g);
}

juce::AudioProcessorEditor* DemoGainProcessor::createEditor()
{
  return new DemoGainEditor(*this);
}

void DemoGainProcessor::getStateInformation(juce::MemoryBlock& destData)
{
  juce::MemoryOutputStream mos(destData, true);
  mos.writeFloat(gainDb);
}

void DemoGainProcessor::setStateInformation(const void* data, int sizeInBytes)
{
  juce::MemoryInputStream mis(data, (size_t) sizeInBytes, false);
  gainDb = mis.readFloat();
}

DemoGainEditor::DemoGainEditor(DemoGainProcessor& p)
  : AudioProcessorEditor(p), processor(p)
{
  setSize(360, 160);
  title.setText(cuedeck::u8s(u8"Editor de prova — CueDeck Demo Gain"), juce::dontSendNotification);
  title.setColour(juce::Label::textColourId, cuedeck::ui::tokens::text);
  addAndMakeVisible(title);

  gainSlider.setRange(-24.0, 12.0, 0.1);
  gainSlider.setValue(processor.getGainDb());
  gainSlider.setTextValueSuffix(" dB");
  gainSlider.onValueChange = [this]
  {
    processor.setGainDb((float) gainSlider.getValue());
  };
  addAndMakeVisible(gainSlider);
}

void DemoGainEditor::paint(juce::Graphics& g)
{
  g.fillAll(cuedeck::ui::tokens::panel);
}

void DemoGainEditor::resized()
{
  auto area = getLocalBounds().reduced(12);
  title.setBounds(area.removeFromTop(28));
  area.removeFromTop(8);
  gainSlider.setBounds(area.removeFromTop(40));
}
}

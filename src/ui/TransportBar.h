#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace cuedeck::ui
{
/** Barra de transporte inferior: GO, cue em standby, Pausa, Stop, PANIC. */
class TransportBar final : public juce::Component
{
public:
  TransportBar();
  ~TransportBar() override = default;

  void paint(juce::Graphics& g) override;
  void paintOverChildren(juce::Graphics& g) override;
  void resized() override;

  std::function<void()> onGo;
  std::function<void()> onPause;
  std::function<void()> onStop;
  std::function<void()> onPanic;

  void setNextCueText(const juce::String& text);
  void setRemainingText(const juce::String& text);

private:
  juce::TextButton goButton { "GO" };
  juce::TextButton pauseButton { "Pausar / Retomar" };
  juce::TextButton stopButton { "Parar tudo" };
  juce::TextButton panicButton { "PANIC" };

  juce::Label nextCueCaption;
  juce::Label nextCueLabel;
  juce::Label remainingLabel;

  static juce::Font segoe(float height, int style = juce::Font::plain);
  static void styleButton(juce::TextButton& button, juce::Colour fill, juce::Colour textColour);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportBar)
};
}

#pragma once

#include "audio/AudioEngine.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Barra de transporte inferior: GO, cue em standby, Pausa, Stop, Corrigir, PANIC. */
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
  std::function<void()> onCorrectLastGo;

  void setNextCueText(const juce::String& text);
  /** Compat: uma linha; preferir setNowPlaying. */
  void setRemainingText(const juce::String& text);
  void setNowPlaying(const std::vector<cuedeck::audio::VoiceSnapshot>& voices);

private:
  juce::TextButton goButton { "GO" };
  juce::TextButton pauseButton { "Pausar / Retomar" };
  juce::TextButton stopButton { "Parar tudo" };
  juce::TextButton correctButton;
  juce::TextButton panicButton { "PANIC" };

  juce::Label nextCueCaption;
  juce::Label nextCueLabel;
  juce::Label nowPlayingLabel;

  static juce::Font segoe(float height, int style = juce::Font::plain);
  static void styleButton(juce::TextButton& button, juce::Colour fill, juce::Colour textColour);
  static juce::String formatClock(double sec);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportBar)
};
}

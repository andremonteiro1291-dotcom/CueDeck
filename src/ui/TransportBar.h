#pragma once

#include "audio/AudioEngine.h"
#include "ui/ShowCounters.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Barra de transporte inferior: GO, painel 3 linhas, Pausa, Stop, Corrigir, PANIC. */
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
  std::function<void(const juce::String& instanceId)> onPauseInstance;
  std::function<void(const juce::String& instanceId)> onStopInstance;
  std::function<void(const juce::String& instanceId, double gainDb)> onInstanceGain;
  std::function<void()> onScrollToOffscreenCue;

  void setNextCueText(const juce::String& text);
  void setAutoFollowText(const juce::String& text);
  void setRemainingText(const juce::String& text);
  void setWarnThresholds(const ShowWarnThresholds& t);
  void setNowPlaying(const std::vector<cuedeck::audio::VoiceSnapshot>& voices);
  void setOffscreenHint(const juce::String& text, bool visible);

private:
  class VoiceRow final : public juce::Component
  {
  public:
    VoiceRow();
    void resized() override;
    void paint(juce::Graphics& g) override;
    void apply(const cuedeck::audio::VoiceSnapshot& v,
               RemainingWarnLevel level,
               TransportBar& owner);

    juce::String instanceId;

  private:
    juce::Label nameLabel;
    juce::Label timeLabel;
    juce::Label gainLabel;
    juce::Slider gainSlider;
    juce::TextButton pauseBtn { "II" };
    juce::TextButton stopBtn { "X" };
    RemainingWarnLevel warn { RemainingWarnLevel::None };
    bool updating { false };
  };

  juce::TextButton goButton { "GO" };
  juce::TextButton pauseButton { "Pausar / Retomar" };
  juce::TextButton stopButton { "Parar tudo" };
  juce::TextButton correctButton;
  juce::TextButton panicButton { "PANIC" };

  juce::Label nextCueCaption;
  juce::Label nextCueLabel;
  juce::Label autoFollowLabel;
  juce::Label overflowLabel;
  juce::TextButton offscreenButton;
  VoiceRow rows[3];
  ShowWarnThresholds warnThresholds;

  static juce::Font segoe(float height, int style = juce::Font::plain);
  static void styleButton(juce::TextButton& button, juce::Colour fill, juce::Colour textColour);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportBar)
};
}

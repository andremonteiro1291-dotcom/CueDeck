#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "control/CommandDispatcher.h"
#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

namespace cuedeck::ui
{
class MainComponent final : public juce::Component
{
public:
  MainComponent();
  ~MainComponent() override;

  void paint(juce::Graphics& g) override;
  void resized() override;

private:
  void refreshStatus();
  void onGo();
  void onStop();
  void onPanic();
  void onSave();
  void onLoad();
  void onPlayDemo();

  cuedeck::persistence::ProjectStore projectStore;
  cuedeck::audio::AudioEngine audioEngine;
  cuedeck::cues::CueScheduler scheduler;
  cuedeck::control::CommandDispatcher commands;

  juce::Label titleLabel;
  juce::Label projectLabel;
  juce::Label statusLabel;
  juce::Label nextCueLabel;
  juce::TextButton goButton { "GO" };
  juce::TextButton pauseButton { "Pausa" };
  juce::TextButton stopButton { "Stop" };
  juce::TextButton panicButton { "PANIC" };
  juce::TextButton playDemoButton { "Tocar WAV demo" };
  juce::TextButton saveButton { "Guardar projecto" };
  juce::TextButton loadButton { "Reabrir projecto" };

  juce::File demoProjectPath;
  juce::File demoWavPath;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
}

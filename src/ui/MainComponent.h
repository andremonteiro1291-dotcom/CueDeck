#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "control/CommandDispatcher.h"
#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"
#include "plugins/PluginHostController.h"

namespace cuedeck::ui
{
class MainComponent final : public juce::Component,
                            private juce::ListBoxModel,
                            private juce::Timer
{
public:
  MainComponent();
  ~MainComponent() override;

  void paint(juce::Graphics& g) override;
  void resized() override;

private:
  int getNumRows() override;
  void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
  void listBoxItemClicked(int row, const juce::MouseEvent&) override;
  void selectedRowsChanged(int lastRowSelected) override;
  void timerCallback() override;

  void refreshStatus();
  void rebuildMixer();
  void onGo();
  void onStop();
  void onPanic();
  void onSave();
  void onLoad();
  void onPlayDemo();
  void onOpenPluginEditor();

  cuedeck::persistence::ProjectStore projectStore;
  cuedeck::audio::AudioEngine audioEngine;
  cuedeck::cues::CueScheduler scheduler;
  cuedeck::control::CommandDispatcher commands;
  cuedeck::plugins::PluginHostController pluginHost;

  juce::Label titleLabel;
  juce::Label projectLabel;
  juce::Label statusLabel;
  juce::Label nextCueLabel;
  juce::Label cueHeaderLabel;
  juce::Label mixerHeaderLabel;

  juce::ListBox cueList { "Cues", this };

  juce::TextButton goButton { "GO" };
  juce::TextButton pauseButton { "Pausa" };
  juce::TextButton stopButton { "Stop" };
  juce::TextButton panicButton { "PANIC" };
  juce::TextButton playDemoButton { "Tocar WAV demo" };
  juce::TextButton saveButton { "Guardar" };
  juce::TextButton loadButton { "Reabrir" };
  juce::TextButton pluginButton { "Editor plugin" };

  struct MixerStrip
  {
    juce::String busId;
    juce::Label name;
    juce::Slider fader;
    juce::Label value;
  };
  juce::OwnedArray<MixerStrip> strips;

  juce::File demoProjectPath;
  juce::File demoWavPath;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
}

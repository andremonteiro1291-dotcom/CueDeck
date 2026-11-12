#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

#include "app/AppSession.h"
#include "ui/SideNav.h"
#include "ui/TopBar.h"
#include "ui/TransportBar.h"
#include "ui/views/CueInspector.h"
#include "ui/views/CueLibraryPanel.h"
#include "ui/views/CuesView.h"
#include "ui/views/MixerView.h"
#include "ui/views/PadsView.h"
#include "ui/views/RoutingView.h"
#include "ui/views/SettingsView.h"
#include "ui/views/TimelineView.h"

namespace cuedeck::ui
{
class MainComponent final : public juce::Component, private juce::Timer
{
public:
  MainComponent();
  ~MainComponent() override;

  void paint(juce::Graphics& g) override;
  void resized() override;
  bool keyPressed(const juce::KeyPress& key) override;

  /** true = pode sair já; false = diálogo assíncrono em curso (callback chama quit). */
  bool requestQuit(std::function<void()> onConfirmed);

private:
  void timerCallback() override;
  void refreshAll();
  void showView(cuedeck::app::AppView view);
  void wireCallbacks();
  void layoutCuesWorkspace(juce::Rectangle<int> area);
  void styleMixerToggle();

  void onGo();
  void onPause();
  void onStop();
  void onPanic();
  void onSave();
  void onSaveAs();
  void onLoad();
  void onOpenPlugin();
  void onImportCueMedia();

  cuedeck::app::AppSession session;

  TopBar topBar;
  SideNav sideNav;
  TransportBar transportBar;

  CuesView cuesView;
  CueInspector cueInspector;
  CueLibraryPanel cueLibrary;
  juce::Viewport cueInspectorViewport;
  juce::TextButton mixerToggle { "Mixer" };
  bool cuesMixerOpen = true;

  PadsView padsView;
  TimelineView timelineView;
  MixerView mixerView;
  RoutingView routingView;
  SettingsView settingsView;

  juce::TextButton saveButton { "Guardar" };
  juce::TextButton saveAsButton { "Guardar como..." };
  juce::TextButton loadButton { "Reabrir" };
  juce::TextButton importButton { "Ficheiro da cue" };
  juce::TextButton pluginButton { "Editor plugin" };
  juce::Label pluginHostNote;
  juce::Label statusBar;
  juce::Label masterLabel;
  juce::Slider masterSlider;
  juce::TooltipWindow tooltipWindow { this, 700 };

  juce::String groupCandidateId;
  juce::Component* activeCentre { nullptr };
  double timelineClockSec { 0.0 };
  double autosaveAccumSec { 0.0 };
  int lastHighlightedPad { -1 };
  bool quitDialogOpen { false };

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
}

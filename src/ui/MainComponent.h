#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/AppSession.h"
#include "ui/SideNav.h"
#include "ui/TopBar.h"
#include "ui/TransportBar.h"
#include "ui/views/CueInspector.h"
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

private:
  void timerCallback() override;
  void refreshAll();
  void showView(cuedeck::app::AppView view);
  void wireCallbacks();

  void onGo();
  void onPause();
  void onStop();
  void onPanic();
  void onSave();
  void onLoad();
  void onOpenPlugin();

  cuedeck::app::AppSession session;

  TopBar topBar;
  SideNav sideNav;
  TransportBar transportBar;

  CuesView cuesView;
  CueInspector cueInspector;
  PadsView padsView;
  TimelineView timelineView;
  MixerView mixerView;
  RoutingView routingView;
  SettingsView settingsView;

  juce::TextButton saveButton { "Guardar" };
  juce::TextButton loadButton { "Reabrir" };
  juce::TextButton pluginButton { "Editor plugin" };

  juce::Component* activeCentre { nullptr };
  double timelineClockSec { 0.0 };
  double displayTimecodeSec { 3720.0 + 18.12 }; // 01:02:18:xx visual
  int lastHighlightedPad { -1 };

  static juce::String formatTimecode(double seconds, int fps = 25);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
}

#include "ui/MainComponent.h"
#include "ui/SideNav.h"
#include "ui/LookAndFeelTokens.h"

#include <iostream>

namespace cuedeck::ui
{
struct MainComponentTestAccess
{
  static bool check(MainComponent& mc)
  {
    // Test SideNav tooltips
    SideNav sideNav;
    sideNav.setCurrentView(AppView::Cues);
    if (sideNav.getTooltip().find("Ctrl+1") == juce::String::npos) return false;

    sideNav.setCurrentView(AppView::Pads);
    if (sideNav.getTooltip().find("Ctrl+2") == juce::String::npos) return false;

    // Test MainComponent transport buttons
    if (! mc.goButton->isVisible()) return false;
    if (! mc.pauseButton->isVisible()) return false;
    if (! mc.stopButton->isVisible()) return false;
    if (! mc.panicButton->isVisible()) return false;

    // Test tooltips exist
    if (mc.goButton->getTooltip().find("GO") == juce::String::npos) return false;
    if (mc.pauseButton->getTooltip().find("Pausa") == juce::String::npos) return false;
    if (mc.stopButton->getTooltip().find("Stop") == juce::String::npos) return false;
    if (mc.panicButton->getTooltip().find("PANIC") == juce::String::npos) return false;

    return true;
  }
};
}

int runMainComponentChecks()
{
  cuedeck::ui::tokens::LookAndFeel theme;
  cuedeck::ui::MainComponent mc;
  mc.setSize(1280, 720);

  if (! cuedeck::ui::MainComponentTestAccess::check(mc))
  {
    std::cerr << "MainComponent/SideNav interaction regressed\n";
    return 1;
  }
  std::cout << "main_component_ok\n";
  return 0;
}

int main()
{
  return runMainComponentChecks();
}
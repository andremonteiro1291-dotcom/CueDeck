#include "persistence/UiWindowStateStore.h"
#include "app/AppPaths.h"

namespace cuedeck::persistence
{
juce::var UiWindowStateStore::toVar(const UiWindowState& state)
{
  auto* o = new juce::DynamicObject();
  o->setProperty("layoutVersion", state.layoutVersion);
  o->setProperty("playbackOpen", state.playbackOpen);
  o->setProperty("libraryOpen", state.libraryOpen);
  o->setProperty("inspectorOpen", state.inspectorOpen);
  o->setProperty("mixerOpen", state.mixerOpen);
  o->setProperty("libraryWidth", state.libraryWidth);
  o->setProperty("libraryHeight", state.libraryHeight);
  o->setProperty("inspectorWidth", state.inspectorWidth);
  o->setProperty("mixerHeight", state.mixerHeight);
  o->setProperty("windowX", state.windowX);
  o->setProperty("windowY", state.windowY);
  o->setProperty("windowW", state.windowW);
  o->setProperty("windowH", state.windowH);
  o->setProperty("windowMaximised", state.windowMaximised);
  return juce::var(o);
}

UiWindowState UiWindowStateStore::fromVar(const juce::var& v)
{
  UiWindowState s;
  if (! v.isObject())
    return s;

  s.present = true;
  s.layoutVersion = (int) v.getProperty("layoutVersion", 2);
  s.playbackOpen = (bool) v.getProperty("playbackOpen", false);
  s.libraryOpen = (bool) v.getProperty("libraryOpen", false);
  s.inspectorOpen = (bool) v.getProperty("inspectorOpen", true);
  s.mixerOpen = (bool) v.getProperty("mixerOpen", false);
  s.libraryWidth = juce::jlimit(160, 640, (int) v.getProperty("libraryWidth", 240));
  s.libraryHeight = juce::jlimit(120, 480, (int) v.getProperty("libraryHeight", 200));
  s.inspectorWidth = juce::jlimit(260, 600, (int) v.getProperty("inspectorWidth", 360));
  s.mixerHeight = juce::jlimit(150, 500, (int) v.getProperty("mixerHeight", 236));
  s.windowX = (int) v.getProperty("windowX", -1);
  s.windowY = (int) v.getProperty("windowY", -1);
  s.windowW = juce::jlimit(800, 10000, (int) v.getProperty("windowW", 1440));
  s.windowH = juce::jlimit(600, 10000, (int) v.getProperty("windowH", 900));
  s.windowMaximised = (bool) v.getProperty("windowMaximised", false);
  return s;
}

juce::File UiWindowStateStore::machineFile()
{
  return cuedeck::app::AppPaths::localRoot().getChildFile("window-state.json");
}

void UiWindowStateStore::saveMachine(const UiWindowState& state)
{
  auto copy = state;
  copy.present = true;
  machineFile().replaceWithText(juce::JSON::toString(toVar(copy), true));
}

UiWindowState UiWindowStateStore::loadMachine()
{
  const auto file = machineFile();
  if (! file.existsAsFile())
    return {};
  return fromVar(juce::JSON::parse(file));
}

UiWindowState UiWindowStateStore::resolveForOpen(const UiWindowState& fromProject)
{
  if (fromProject.present)
    return fromProject;
  const auto machine = loadMachine();
  if (machine.present)
    return machine;
  return {};
}
}

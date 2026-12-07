#include "persistence/AppPreferences.h"
#include "app/AppPaths.h"

namespace cuedeck::persistence
{
juce::File AppPreferences::preferencesFile() const
{
  return cuedeck::app::AppPaths::roamingRoot().getChildFile("app-preferences.json");
}

void AppPreferences::load()
{
  autoSaveEnabled = false;
  autoSaveIntervalMinutes = 5;

  const auto file = preferencesFile();
  if (! file.existsAsFile())
    return;

  const auto parsed = juce::JSON::parse(file);
  if (auto* obj = parsed.getDynamicObject())
  {
    autoSaveEnabled = (bool) obj->getProperty("autoSaveEnabled");
    const int minutes = (int) obj->getProperty("autoSaveIntervalMinutes");
    if (minutes >= 1)
      autoSaveIntervalMinutes = juce::jlimit(1, 24 * 60, minutes);
  }
}

void AppPreferences::save() const
{
  auto* obj = new juce::DynamicObject();
  obj->setProperty("autoSaveEnabled", autoSaveEnabled);
  obj->setProperty("autoSaveIntervalMinutes", autoSaveIntervalMinutes);
  preferencesFile().replaceWithText(juce::JSON::toString(juce::var(obj), true));
}

void AppPreferences::setAutoSaveEnabled(bool enabled)
{
  autoSaveEnabled = enabled;
  save();
}

void AppPreferences::setAutoSaveIntervalMinutes(int minutes)
{
  autoSaveIntervalMinutes = juce::jlimit(1, 24 * 60, minutes);
  save();
}
}

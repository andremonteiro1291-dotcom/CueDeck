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
  uiLanguage = "pt-PT";
  mediaIngestMode = "link";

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
    const auto lang = obj->getProperty("uiLanguage").toString().trim();
    if (lang.isNotEmpty())
      uiLanguage = lang;
    const auto ingest = obj->getProperty("mediaIngestMode").toString().trim().toLowerCase();
    if (ingest == "link" || ingest == "copy" || ingest == "move")
      mediaIngestMode = ingest;
  }
}

void AppPreferences::save() const
{
  auto* obj = new juce::DynamicObject();
  obj->setProperty("autoSaveEnabled", autoSaveEnabled);
  obj->setProperty("autoSaveIntervalMinutes", autoSaveIntervalMinutes);
  obj->setProperty("uiLanguage", uiLanguage);
  obj->setProperty("mediaIngestMode", mediaIngestMode);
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

void AppPreferences::setUiLanguage(const juce::String& code)
{
  const auto trimmed = code.trim();
  if (trimmed.isEmpty() || uiLanguage == trimmed)
    return;
  uiLanguage = trimmed;
  save();
}

void AppPreferences::setMediaIngestMode(const juce::String& mode)
{
  const auto trimmed = mode.trim().toLowerCase();
  if (trimmed != "link" && trimmed != "copy" && trimmed != "move")
    return;
  if (mediaIngestMode == trimmed)
    return;
  mediaIngestMode = trimmed;
  save();
}
}

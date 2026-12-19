#include "persistence/AppPreferences.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

#include <cmath>

namespace cuedeck::persistence
{
juce::File AppPreferences::preferencesFile() const
{
  return cuedeck::app::AppPaths::roamingRoot().getChildFile("app-preferences.json");
}

namespace
{
juce::String sanitizeHex(const juce::String& hex, const juce::String& fallback)
{
  auto h = hex.trim().trimCharactersAtStart("#").toUpperCase();
  if (h.length() != 6)
    return fallback;
  for (int i = 0; i < 6; ++i)
  {
    const auto c = h[i];
    if (! ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'F')))
      return fallback;
  }
  return h;
}
}

void AppPreferences::load()
{
  autoSaveEnabled = false;
  autoSaveIntervalMinutes = 5;
  uiLanguage = "pt-PT";
  mediaIngestMode = "link";
  sectionColourGeral = "39BFD0";
  sectionColourAudio = "5B8DEF";
  sectionColourRemoto = "54C78A";
  sectionColourAtalhos = "E6B45D";
  sectionColourMidi = "A78BFA";
  sectionColourSync = "A9B5C4";
  productionPageMessage.clear();
  productionEndingWarnText.clear();
  remoteControlEnabled = true;
  defaultCueTransition = "Manual";
  defaultCueFadeInSec = 0.0;
  defaultCueFadeOutSec = 0.0;
  defaultCueGainDb = 0.0;
  defaultCueLoop = false;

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
    productionPageMessage = obj->getProperty("productionPageMessage").toString().trim();
    if (productionPageMessage.length() > 240)
      productionPageMessage = productionPageMessage.substring(0, 240);
    productionEndingWarnText = obj->getProperty("productionEndingWarnText").toString().trim();
    if (productionEndingWarnText.length() > 240)
      productionEndingWarnText = productionEndingWarnText.substring(0, 240);
    // Chave ausente → activo (defeito pedido pelo André).
    if (obj->hasProperty("remoteControlEnabled"))
      remoteControlEnabled = (bool) obj->getProperty("remoteControlEnabled");
    const auto tr = obj->getProperty("defaultCueTransition").toString().trim();
    if (tr.equalsIgnoreCase("Manual") || tr.equalsIgnoreCase("AutoContinue")
        || tr.equalsIgnoreCase("AutoFollow") || tr.equalsIgnoreCase("Time"))
      defaultCueTransition = tr;
    if (obj->hasProperty("defaultCueFadeInSec"))
      defaultCueFadeInSec = juce::jmax(0.0, (double) obj->getProperty("defaultCueFadeInSec"));
    if (obj->hasProperty("defaultCueFadeOutSec"))
      defaultCueFadeOutSec = juce::jmax(0.0, (double) obj->getProperty("defaultCueFadeOutSec"));
    if (obj->hasProperty("defaultCueGainDb"))
      defaultCueGainDb = juce::jlimit(-120.0, 24.0, (double) obj->getProperty("defaultCueGainDb"));
    if (obj->hasProperty("defaultCueLoop"))
      defaultCueLoop = (bool) obj->getProperty("defaultCueLoop");
    if (auto* colours = obj->getProperty("sectionColours").getDynamicObject())
    {
      sectionColourGeral = sanitizeHex(colours->getProperty("geral").toString(), sectionColourGeral);
      sectionColourAudio = sanitizeHex(colours->getProperty("audio").toString(), sectionColourAudio);
      sectionColourRemoto = sanitizeHex(colours->getProperty("remoto").toString(), sectionColourRemoto);
      sectionColourAtalhos = sanitizeHex(colours->getProperty("atalhos").toString(), sectionColourAtalhos);
      sectionColourMidi = sanitizeHex(colours->getProperty("midi").toString(), sectionColourMidi);
      sectionColourSync = sanitizeHex(colours->getProperty("sync").toString(), sectionColourSync);
    }
  }
}

void AppPreferences::save() const
{
  auto* obj = new juce::DynamicObject();
  obj->setProperty("autoSaveEnabled", autoSaveEnabled);
  obj->setProperty("autoSaveIntervalMinutes", autoSaveIntervalMinutes);
  obj->setProperty("uiLanguage", uiLanguage);
  obj->setProperty("mediaIngestMode", mediaIngestMode);
  obj->setProperty("productionPageMessage", productionPageMessage);
  obj->setProperty("productionEndingWarnText", productionEndingWarnText);
  obj->setProperty("remoteControlEnabled", remoteControlEnabled);
  obj->setProperty("defaultCueTransition", defaultCueTransition);
  obj->setProperty("defaultCueFadeInSec", defaultCueFadeInSec);
  obj->setProperty("defaultCueFadeOutSec", defaultCueFadeOutSec);
  obj->setProperty("defaultCueGainDb", defaultCueGainDb);
  obj->setProperty("defaultCueLoop", defaultCueLoop);
  auto* colours = new juce::DynamicObject();
  colours->setProperty("geral", sectionColourGeral);
  colours->setProperty("audio", sectionColourAudio);
  colours->setProperty("remoto", sectionColourRemoto);
  colours->setProperty("atalhos", sectionColourAtalhos);
  colours->setProperty("midi", sectionColourMidi);
  colours->setProperty("sync", sectionColourSync);
  obj->setProperty("sectionColours", juce::var(colours));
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

void AppPreferences::setProductionPageMessage(const juce::String& text)
{
  auto next = text.trim();
  if (next.length() > 240)
    next = next.substring(0, 240);
  if (productionPageMessage == next)
    return;
  productionPageMessage = next;
  save();
}

void AppPreferences::setProductionEndingWarnText(const juce::String& text)
{
  auto next = text.trim();
  if (next.length() > 240)
    next = next.substring(0, 240);
  if (productionEndingWarnText == next)
    return;
  productionEndingWarnText = next;
  save();
}

juce::String AppPreferences::effectiveProductionEndingWarnText() const
{
  if (productionEndingWarnText.isNotEmpty())
    return productionEndingWarnText;
  return cuedeck::u8s(u8"A terminar · próxima a seguir");
}

void AppPreferences::setRemoteControlEnabled(bool enabled)
{
  if (remoteControlEnabled == enabled)
    return;
  remoteControlEnabled = enabled;
  save();
}

void AppPreferences::setDefaultCueTransition(const juce::String& transition)
{
  const auto t = transition.trim();
  if (! (t.equalsIgnoreCase("Manual") || t.equalsIgnoreCase("AutoContinue")
         || t.equalsIgnoreCase("AutoFollow") || t.equalsIgnoreCase("Time")))
    return;
  if (defaultCueTransition == t)
    return;
  defaultCueTransition = t;
  save();
}

void AppPreferences::setDefaultCueFadeInSec(double sec)
{
  const double next = juce::jmax(0.0, sec);
  if (std::abs(defaultCueFadeInSec - next) < 1.0e-9)
    return;
  defaultCueFadeInSec = next;
  save();
}

void AppPreferences::setDefaultCueFadeOutSec(double sec)
{
  const double next = juce::jmax(0.0, sec);
  if (std::abs(defaultCueFadeOutSec - next) < 1.0e-9)
    return;
  defaultCueFadeOutSec = next;
  save();
}

void AppPreferences::setDefaultCueGainDb(double db)
{
  const double next = juce::jlimit(-120.0, 24.0, db);
  if (std::abs(defaultCueGainDb - next) < 1.0e-9)
    return;
  defaultCueGainDb = next;
  save();
}

void AppPreferences::setDefaultCueLoop(bool loop)
{
  if (defaultCueLoop == loop)
    return;
  defaultCueLoop = loop;
  save();
}

juce::String AppPreferences::sectionColour(const juce::String& sectionKey) const
{
  const auto key = sectionKey.trim().toLowerCase();
  if (key == "geral") return sectionColourGeral;
  if (key == "audio" || key == cuedeck::u8s(u8"áudio")) return sectionColourAudio;
  if (key == "remoto") return sectionColourRemoto;
  if (key == "atalhos") return sectionColourAtalhos;
  if (key == "midi") return sectionColourMidi;
  if (key == "sync") return sectionColourSync;
  return sectionColourGeral;
}

void AppPreferences::setSectionColour(const juce::String& sectionKey, const juce::String& colourHex)
{
  const auto key = sectionKey.trim().toLowerCase();
  const auto fallback = sectionColour(key);
  const auto hex = sanitizeHex(colourHex, fallback);
  juce::String* target = nullptr;
  if (key == "geral") target = &sectionColourGeral;
  else if (key == "audio" || key == cuedeck::u8s(u8"áudio")) target = &sectionColourAudio;
  else if (key == "remoto") target = &sectionColourRemoto;
  else if (key == "atalhos") target = &sectionColourAtalhos;
  else if (key == "midi") target = &sectionColourMidi;
  else if (key == "sync") target = &sectionColourSync;
  if (target == nullptr || *target == hex)
    return;
  *target = hex;
  save();
}
}

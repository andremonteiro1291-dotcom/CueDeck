#include "PluginCatalog.h"

#include "BuiltinEffects.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

#include <algorithm>

namespace cuedeck::plugins
{
namespace
{
constexpr const char* kCacheKey = "vst3KnownPluginList";
}

PluginCatalog::PluginCatalog()
{
  juce::addDefaultFormatsToManager(formatManager);

  juce::PropertiesFile::Options options;
  options.applicationName = "CueDeck";
  options.filenameSuffix = "plugins.xml";
  options.folderName = "CueDeck";
  options.osxLibrarySubFolder = "Application Support";
  options.commonToAllUsers = false;
  options.storageFormat = juce::PropertiesFile::storeAsXML;
  cacheProperties.setStorageParameters(options);

  loadCache();
}

void PluginCatalog::loadCache()
{
  effects.clear();
  knownList.clear();
  if (auto* settings = cacheProperties.getUserSettings())
  {
    const auto xmlText = settings->getValue(kCacheKey);
    if (xmlText.isNotEmpty())
      if (auto xml = juce::XmlDocument::parse(xmlText))
        knownList.recreateFromXml(*xml);
  }
  rebuildEffectsFromList();
  if (effects.empty())
    status = cuedeck::u8s(u8"Sem cache de módulos VST3. Clique em Atualizar para analisar as pastas do host.");
  else
    status = juce::String((int) effects.size())
               + cuedeck::u8s(u8" processadores VST3 em cache. Atualizar reanalisa (host em processo; sem OOP).");
}

void PluginCatalog::saveCache()
{
  if (auto* settings = cacheProperties.getUserSettings())
  {
    if (auto xml = knownList.createXml())
    {
      settings->setValue(kCacheKey, xml->toString());
      settings->saveIfNeeded();
    }
  }
}

bool PluginCatalog::rescan(juce::String& statusMessage)
{
  statusMessage.clear();
#if ! JUCE_PLUGINHOST_VST3
  statusMessage = cuedeck::u8s(u8"O host VST3 (IComponent/IAudioProcessor) está desativado nesta compilação.");
  status = statusMessage;
  return false;
#else
  juce::AudioPluginFormat* vst3 = nullptr;
  for (int i = 0; i < formatManager.getNumFormats(); ++i)
  {
    auto* format = formatManager.getFormat(i);
    if (format != nullptr && format->getName().containsIgnoreCase("VST3"))
    {
      vst3 = format;
      break;
    }
  }
  if (vst3 == nullptr)
  {
    statusMessage = cuedeck::u8s(u8"Formato VST3 indisponível no AudioPluginFormatManager do host.");
    status = statusMessage;
    return false;
  }

  knownList.clear();
  juce::FileSearchPath searchPath = vst3->getDefaultLocationsToSearch();
  const juce::File deadMansPedal = cuedeck::app::AppPaths::roamingRoot()
                                     .getChildFile("plugin-scan-failed.txt");

  juce::PluginDirectoryScanner scanner(knownList, *vst3, searchPath, true, deadMansPedal, true);
  juce::String nameBeingScanned;
  while (scanner.scanNextFile(true, nameBeingScanned))
  {
    // Scan síncrono em processo; progressão implícita pelo loop.
  }

  rebuildEffectsFromList();
  saveCache();
  statusMessage = juce::String((int) effects.size())
                    + cuedeck::u8s(u8" processadores VST3 encontrados. Scan no host em processo — plug-ins maus podem crashar.");
  status = statusMessage;
  return true;
#endif
}

const juce::PluginDescription* PluginCatalog::getEffect(int index) const noexcept
{
  if (! juce::isPositiveAndBelow(index, (int) effects.size()))
    return nullptr;
  return &effects[(size_t) index];
}

std::vector<int> PluginCatalog::filter(const juce::String& query) const
{
  std::vector<int> out;
  const auto q = query.trim();
  for (int i = 0; i < (int) effects.size(); ++i)
  {
    const auto& d = effects[(size_t) i];
    if (q.isEmpty()
        || d.name.containsIgnoreCase(q)
        || d.manufacturerName.containsIgnoreCase(q)
        || d.fileOrIdentifier.containsIgnoreCase(q)
        || d.pluginFormatName.containsIgnoreCase(q))
      out.push_back(i);
  }
  return out;
}

void PluginCatalog::rebuildEffectsFromList()
{
  effects.clear();
  const auto types = knownList.getTypes();
  for (const auto& type : types)
  {
    if (type.isInstrument)
      continue;
    if (! type.pluginFormatName.containsIgnoreCase("VST3"))
      continue;
    effects.push_back(type);
  }
  std::sort(effects.begin(), effects.end(), [](const juce::PluginDescription& a, const juce::PluginDescription& b)
  {
    const int byName = a.name.compareIgnoreCase(b.name);
    if (byName != 0)
      return byName < 0;
    return a.manufacturerName.compareIgnoreCase(b.manufacturerName) < 0;
  });
  const auto builtins = builtinEffectDescriptions();
  effects.insert(effects.begin(), builtins.begin(), builtins.end());
}
}

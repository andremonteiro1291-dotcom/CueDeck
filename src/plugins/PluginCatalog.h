#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_data_structures/juce_data_structures.h>

#include <functional>
#include <vector>

namespace cuedeck::plugins
{
/** Host inventory of VST3 effect modules (KnownPluginList + on-disk cache).
    Scan runs in-process as the VST3 host — a crashing plug-in can take down the app. */
class PluginCatalog
{
public:
  PluginCatalog();
  ~PluginCatalog() = default;

  PluginCatalog(const PluginCatalog&) = delete;
  PluginCatalog& operator=(const PluginCatalog&) = delete;

  /** Load cache; empty cache does not auto-scan (UI asks for refresh). */
  void loadCache();
  void saveCache();

  /** Synchronous scan of default VST3 search paths. False if VST3 host support is off. */
  bool rescan(juce::String& statusMessage);

  int getNumEffects() const noexcept { return (int) effects.size(); }
  const juce::PluginDescription* getEffect(int index) const noexcept;
  /** Índices em `effects` que correspondem à pesquisa (nome, fabricante ou caminho). */
  std::vector<int> filter(const juce::String& query) const;

  bool isEmpty() const noexcept { return effects.empty(); }
  juce::String lastStatus() const { return status; }

private:
  void rebuildEffectsFromList();

  juce::AudioPluginFormatManager formatManager;
  juce::KnownPluginList knownList;
  juce::ApplicationProperties cacheProperties;
  std::vector<juce::PluginDescription> effects;
  juce::String status;
};
}

#include "BuiltinEffects.h"
#include "app/Utf8.h"
#include "plugins/vendor/FrequalizerHostDefs.h"

// Frequalizer (BSD-3-Clause) — Daniel Walz / Foleys Finest Audio. DSP + editor originais.
#include "FrequalizerProcessor.h"

namespace cuedeck::plugins
{
namespace
{
constexpr const char* kEqId = "cuedeck://builtin/eq";
constexpr const char* kZlEqId = "cuedeck://builtin/zl-eq";
constexpr const char* kZlCompId = "cuedeck://builtin/zl-compressor";
constexpr const char* kZlLimId = "cuedeck://builtin/zl-limiter";

struct ZlBundleInfo
{
  const char* id;
  const char* bundleFolder; // relativo a plugins/ junto do EXE
  const char* displayName;
};

constexpr ZlBundleInfo kZlBundles[] = {
  { kZlEqId, "ZL Equalizer 2.vst3", "ZL Equalizer 2" },
  { kZlCompId, "ZL Compressor.vst3", "ZL Compressor" },
  { kZlLimId, "ZL Limiter.vst3", "ZL Limiter" },
};

static juce::PluginDescription makeBuiltinDesc(const char* id, const char* name,
                                               const char* manufacturer)
{
  juce::PluginDescription d;
  d.name = juce::String(name);
  d.descriptiveName = d.name;
  d.manufacturerName = manufacturer;
  d.pluginFormatName = "CueDeck Built-in";
  d.isInstrument = false;
  d.fileOrIdentifier = id;
  return d;
}

static juce::File pluginsDirBesideExe()
{
  return juce::File::getSpecialLocation(juce::File::currentExecutableFile)
    .getParentDirectory()
    .getChildFile("plugins");
}

static juce::File pluginsDirFromSourceTree()
{
#if defined(CUEDECK_SOURCE_DIR)
  return juce::File(juce::CharPointer_UTF8(CUEDECK_SOURCE_DIR))
    .getChildFile("third_party")
    .getChildFile("zl_bundled");
#else
  return {};
#endif
}
} // namespace

bool isBuiltinEffectId(const juce::String& id)
{
  if (id == kEqId)
    return true;
  for (const auto& zl : kZlBundles)
    if (id == zl.id)
      return true;
  return false;
}

bool isBundledZlBuiltinId(const juce::String& id)
{
  for (const auto& zl : kZlBundles)
    if (id == zl.id)
      return true;
  return false;
}

juce::File resolveBundledZlPluginPath(const juce::String& id)
{
  const char* folder = nullptr;
  for (const auto& zl : kZlBundles)
  {
    if (id == zl.id)
    {
      folder = zl.bundleFolder;
      break;
    }
  }
  if (folder == nullptr)
    return {};

  const auto besideExe = pluginsDirBesideExe().getChildFile(folder);
  if (besideExe.isDirectory() || besideExe.existsAsFile())
    return besideExe;

  const auto fromSource = pluginsDirFromSourceTree().getChildFile(folder);
  if (fromSource.isDirectory() || fromSource.existsAsFile())
    return fromSource;

  return {};
}

std::unique_ptr<juce::AudioProcessor> createBuiltinEffect(const juce::String& id)
{
  // Frequalizer: processador compilado no host.
  // Família ZL: carregada via VST3 empacotado (DSP + editor oficiais) — ver PluginChain.
  if (id == kEqId)
    return std::make_unique<FrequalizerAudioProcessor>();
  return nullptr;
}

juce::Array<juce::PluginDescription> builtinEffectDescriptions()
{
  juce::Array<juce::PluginDescription> list;
  list.add(makeBuiltinDesc(kEqId, "Frequalizer EQ", "Foleys Finest Audio"));
  list.add(makeBuiltinDesc(kZlEqId, "ZL Equalizer 2", "ZL Audio (AGPLv3)"));
  list.add(makeBuiltinDesc(kZlCompId, "ZL Compressor", "ZL Audio (AGPLv3)"));
  list.add(makeBuiltinDesc(kZlLimId, "ZL Limiter", "ZL Audio (AGPLv3)"));
  return list;
}
}

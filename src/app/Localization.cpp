#include "app/Localization.h"
#include "app/Utf8.h"

#include "LocalesData.h"

#include <algorithm>

namespace cuedeck::app
{
namespace
{
juce::String namedResourceAsUtf8(const char* resourceName)
{
  int size = 0;
  if (auto* data = cuedeck_locales::getNamedResource(resourceName, size))
    if (size > 0)
      // BinaryData não é necessariamente NUL-terminated: passar tamanho.
      return juce::String::fromUTF8(reinterpret_cast<const char*>(data), size);
  return {};
}
}

Localization& Localization::instance()
{
  static Localization loc;
  return loc;
}

void Localization::initialise(const juce::String& preferredCode)
{
  if (catalogues.empty())
    loadEmbeddedCatalogues();

  // Se o BinaryData falhar, tentar ficheiros em locales/ junto da árvore fonte (dev).
  if (catalogues.empty())
  {
    const auto srcLocales = juce::File(CUEDECK_SOURCE_DIR).getChildFile("locales");
    loadExternalOverrides(srcLocales);
  }

  if (! setLanguage(preferredCode) && ! setLanguage("pt-PT"))
    currentCode = "pt-PT";
}

void Localization::loadEmbeddedCatalogues()
{
  // Nomes gerados pelo juce_add_binary_data (hífens removidos: pt-PT.json → ptPT_json).
  // Preferir a lista gerada para não dessincronizar com LocalesData.h.
  for (int i = 0; i < cuedeck_locales::namedResourceListSize; ++i)
  {
    const char* resourceName = cuedeck_locales::namedResourceList[i];
    if (resourceName == nullptr)
      continue;

    const auto text = namedResourceAsUtf8(resourceName);
    if (text.isEmpty())
    {
      DBG("CueDeck i18n: recurso BinaryData vazio: " << resourceName);
      continue;
    }

    Catalogue cat;
    juce::String error;
    if (! loadCatalogueFromJson(text, cat, error))
    {
      DBG("CueDeck i18n: falha a carregar " << resourceName << cuedeck::u8s(u8" — ") << error);
      continue;
    }
    catalogues[cat.info.code] = std::move(cat);
  }

  jassert(! catalogues.empty());
}

void Localization::loadExternalOverrides(const juce::File& localesDir)
{
  if (! localesDir.isDirectory())
    return;

  for (const auto& entry : juce::RangedDirectoryIterator(localesDir, false, "*.json",
                                                          juce::File::findFiles))
  {
    const auto text = entry.getFile().loadFileAsString();
    Catalogue cat;
    juce::String error;
    if (! loadCatalogueFromJson(text, cat, error))
    {
      DBG(cuedeck::u8s(u8"CueDeck i18n: override inválido ") << entry.getFile().getFileName() << " — " << error);
      continue;
    }
    catalogues[cat.info.code] = std::move(cat);
  }
}

bool Localization::loadCatalogueFromJson(const juce::String& jsonText, Catalogue& out, juce::String& error) const
{
  const auto parsed = juce::JSON::parse(jsonText);
  auto* root = parsed.getDynamicObject();
  if (root == nullptr)
  {
    error = cuedeck::u8s(u8"JSON inválido");
    return false;
  }

  out.info.code = root->getProperty("locale").toString().trim();
  out.info.nativeName = root->getProperty("name").toString().trim();
  if (out.info.code.isEmpty())
  {
    error = "campo locale em falta";
    return false;
  }
  if (out.info.nativeName.isEmpty())
    out.info.nativeName = out.info.code;

  out.strings.clear();
  const auto stringsVar = root->getProperty("strings");
  if (auto* stringsObj = stringsVar.getDynamicObject())
  {
    for (const auto& prop : stringsObj->getProperties())
    {
      // Valores JSON já em UTF-8 via juce::JSON::parse.
      out.strings[prop.name.toString()] = prop.value.toString();
    }
  }

  if (out.strings.empty())
  {
    error = "objecto strings vazio";
    return false;
  }
  return true;
}

const Localization::Catalogue* Localization::findCatalogue(const juce::String& code) const
{
  const auto it = catalogues.find(code);
  return it != catalogues.end() ? &it->second : nullptr;
}

bool Localization::setLanguage(const juce::String& code)
{
  if (findCatalogue(code) == nullptr)
    return false;

  if (currentCode == code)
    return true;

  currentCode = code;
  if (onLanguageChanged)
    onLanguageChanged();
  return true;
}

juce::String Localization::translate(const juce::String& key) const
{
  if (const auto* current = findCatalogue(currentCode))
  {
    const auto it = current->strings.find(key);
    if (it != current->strings.end() && it->second.isNotEmpty())
      return it->second;
  }

  if (currentCode != "pt-PT")
  {
    if (const auto* pt = findCatalogue("pt-PT"))
    {
      const auto it = pt->strings.find(key);
      if (it != pt->strings.end() && it->second.isNotEmpty())
        return it->second;
    }
  }

  // Nunca devolver chave crua (ex. welcome.open_other) na UI.
  // Último recurso: qualquer outro catálogo que tenha a chave.
  for (const auto& [code, cat] : catalogues)
  {
    juce::ignoreUnused(code);
    const auto it = cat.strings.find(key);
    if (it != cat.strings.end() && it->second.isNotEmpty())
      return it->second;
  }

  return key;
}

juce::String Localization::translate(const juce::String& key, const juce::String& fallbackPt) const
{
  const auto resolved = translate(key);
  if (resolved != key)
    return resolved;
  return fallbackPt.isNotEmpty() ? fallbackPt : key;
}

std::vector<LanguageInfo> Localization::availableLanguages() const
{
  std::vector<LanguageInfo> out;
  out.reserve(catalogues.size());
  for (const auto& [code, cat] : catalogues)
  {
    juce::ignoreUnused(code);
    out.push_back(cat.info);
  }
  std::sort(out.begin(), out.end(),
            [](const LanguageInfo& a, const LanguageInfo& b) { return a.code < b.code; });
  return out;
}
}

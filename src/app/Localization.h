#pragma once

#include <juce_core/juce_core.h>
#include "app/Utf8.h"

#include <functional>
#include <map>
#include <vector>

namespace cuedeck::app
{
/** Metadados de um pacote de idioma (código BCP-47 simplificado). */
struct LanguageInfo
{
  juce::String code;       // ex. "pt-PT"
  juce::String nativeName; // ex. Português (Portugal)
};

/**
 * Localização da UI: carrega JSON UTF-8 (BinaryData + pasta opcional).
 * Fallback: idioma activo → pt-PT → chave.
 */
class Localization
{
public:
  static Localization& instance();

  /** Carrega idiomas embutidos e preferência; seguro chamar várias vezes. */
  void initialise(const juce::String& preferredCode = "pt-PT");

  /** Pasta opcional: Documentos/CueDeck/locales/*.json (sobrepõe / acrescenta). */
  void loadExternalOverrides(const juce::File& localesDir);

  bool setLanguage(const juce::String& code);
  juce::String getLanguage() const { return currentCode; }
  juce::String translate(const juce::String& key) const;
  /** Atalho com fallback embutido (pt-PT) se a chave faltar. */
  juce::String translate(const juce::String& key, const juce::String& fallbackPt) const;

  std::vector<LanguageInfo> availableLanguages() const;

  std::function<void()> onLanguageChanged;

private:
  Localization() = default;

  struct Catalogue
  {
    LanguageInfo info;
    std::map<juce::String, juce::String> strings;
  };

  bool loadCatalogueFromJson(const juce::String& jsonText, Catalogue& out, juce::String& error) const;
  void loadEmbeddedCatalogues();
  const Catalogue* findCatalogue(const juce::String& code) const;

  juce::String currentCode { "pt-PT" };
  std::map<juce::String, Catalogue> catalogues;
};
}

namespace cuedeck
{
/** Traduz chave i18n (UTF-8 seguro). Preferir a u8s para texto de UI. */
inline juce::String tr(const char* key)
{
  return app::Localization::instance().translate(juce::String(key));
}

inline juce::String tr(const juce::String& key)
{
  return app::Localization::instance().translate(key);
}

inline juce::String tr(const char* key, const char8_t* fallbackPt)
{
  return app::Localization::instance().translate(
      juce::String(key),
      juce::String(juce::CharPointer_UTF8(reinterpret_cast<const char*>(fallbackPt))));
}
}

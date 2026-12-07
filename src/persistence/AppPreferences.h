#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::persistence
{
/**
 * Preferências da app (máquina/utilizador), fora do .cuedeck.
 * Ficheiro: %APPDATA%\CueDeck\app-preferences.json
 */
class AppPreferences
{
public:
  void load();
  void save() const;

  bool autoSaveEnabled = false;
  /** Intervalo em minutos (mínimo 1). */
  int autoSaveIntervalMinutes = 5;
  /** Código BCP-47 simplificado (ex. pt-PT, en-US). */
  juce::String uiLanguage { "pt-PT" };
  /**
   * Como gravar média nas cues:
   * - link: caminho absoluto no sítio original (defeito)
   * - copy: copiar para a pasta media do projecto
   * - move: mover para a pasta media do projecto
   */
  juce::String mediaIngestMode { "link" };

  void setAutoSaveEnabled(bool enabled);
  void setAutoSaveIntervalMinutes(int minutes);
  void setUiLanguage(const juce::String& code);
  void setMediaIngestMode(const juce::String& mode);

  juce::File preferencesFile() const;
};
}

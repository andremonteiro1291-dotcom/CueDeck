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

  void setAutoSaveEnabled(bool enabled);
  void setAutoSaveIntervalMinutes(int minutes);

  juce::File preferencesFile() const;
};
}

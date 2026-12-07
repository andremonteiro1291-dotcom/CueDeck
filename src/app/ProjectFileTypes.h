#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::app
{
/** Extensão e filtros de ficheiro de projecto CueDeck. */
struct ProjectFileTypes
{
  static constexpr const char* extension = ".cuedeck";
  /** Abrir: .cuedeck + legado .json */
  static constexpr const char* openWildcard = "*.cuedeck;*.json";
  /** Guardar como: preferir .cuedeck */
  static constexpr const char* saveWildcard = "*.cuedeck;*.json";

  static bool isProjectFile(const juce::File& file)
  {
    return file.hasFileExtension(".cuedeck") || file.hasFileExtension(".json");
  }

  static juce::File withDefaultExtension(juce::File file)
  {
    if (isProjectFile(file))
      return file;
    return file.withFileExtension("cuedeck");
  }
};
}

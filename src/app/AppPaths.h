#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::app
{
/**
 * Raízes de pastas do CueDeck no Windows (e equivalentes noutras plataformas).
 * Ver docs/instalacao-estrutura.md.
 */
struct AppPaths
{
  /** Pasta do executável (Program Files\CueDeck ou pasta do zip portátil). */
  static juce::File installRoot();

  /** %APPDATA%\CueDeck — preferências, recentes, cache VST3. */
  static juce::File roamingRoot();

  /** %LOCALAPPDATA%\CueDeck — crashes, logs, temp, cache local. */
  static juce::File localRoot();

  /** Documentos\CueDeck — exports e default de diálogos. */
  static juce::File documentsRoot();

  static juce::File crashesDirectory();
  static juce::File logsDirectory();
  static juce::File tempDirectory();
  static juce::File cacheDirectory();

  /** Garante que a pasta existe; devolve-a. */
  static juce::File ensureDirectory(const juce::File& dir);
};
}

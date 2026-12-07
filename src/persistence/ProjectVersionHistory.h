#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::persistence
{
/**
 * Histórico de versões do projecto: no máximo 10 cópias, FIFO contínuo
 * (a mais antiga sai quando entra uma nova). Em %LOCALAPPDATA%\CueDeck\history\.
 */
class ProjectVersionHistory
{
public:
  static constexpr int kMaxVersions = 10;

  struct Entry
  {
    juce::File file;
    juce::Time savedAt;
    juce::String label; // ex. "2026-12-07 05:04"
  };

  /** Pasta do histórico para um ficheiro de projecto. */
  static juce::File historyDirectoryFor(const juce::File& projectFile);

  /** Lista até 10 entradas, da mais recente para a mais antiga. */
  static std::vector<Entry> list(const juce::File& projectFile);

  /**
   * Copia o projecto actual para o histórico (FIFO: apaga a 11.ª mais antiga).
   * Não altera o ficheiro de projecto.
   */
  static bool pushSnapshot(const juce::File& projectFile, juce::String& error);

  /** Restaura uma entrada do histórico para o caminho do projecto (com backup .bak do ProjectStore). */
  static bool restoreEntry(const juce::File& projectFile,
                           const juce::File& historyEntry,
                           juce::String& error);
};
}

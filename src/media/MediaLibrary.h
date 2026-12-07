#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::media
{
/** Metadados de um ficheiro de média na biblioteca. */
struct MediaEntry
{
  juce::String relativePath;
  juce::String displayName;
  double durationSec = 0.0;
  int channels = 0;
  double sampleRate = 0.0;
};

/**
 * Biblioteca de ficheiros de áudio (demo / project media).
 * Relativos: pasta do projecto (pacote), depois CUEDECK_SOURCE_DIR.
 */
class MediaLibrary
{
public:
  /** Raiz temporária para resolver caminhos relativos a um .cuedeck / pasta de pacote. */
  struct ScopedProjectRoot
  {
    explicit ScopedProjectRoot(const juce::File& projectDir);
    ~ScopedProjectRoot();
    ScopedProjectRoot(const ScopedProjectRoot&) = delete;
    ScopedProjectRoot& operator=(const ScopedProjectRoot&) = delete;
  private:
    juce::File previous;
  };

  /** Define a pasta do projecto aberto (pai do .cuedeck). Vazio = só CUEDECK_SOURCE_DIR. */
  static void setProjectRoot(const juce::File& projectDir);
  static juce::File projectRoot();

  /** Varre a pasta (ex. assets/demo) e preenche a lista de entradas. */
  void scanDemoFolder(const juce::File& root);

  const std::vector<MediaEntry>& getEntries() const noexcept { return entries; }
  void clear() { entries.clear(); }

  /**
   * Absolute → devolve directamente.
   * Relativo → projectRoot (pacote), depois CUEDECK_SOURCE_DIR.
   */
  static juce::File resolvePath(const juce::String& relativeOrAbsolute);

  /** Confirma que o ficheiro existe e que um decoder JUCE o abre. */
  static bool probeReadable(const juce::File& file, double& durationSec, juce::String& error);

private:
  std::vector<MediaEntry> entries;
  static juce::File& projectRootMutable();
};
}

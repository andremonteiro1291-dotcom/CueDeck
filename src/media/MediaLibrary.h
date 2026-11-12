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
 * Caminhos relativos resolvem-se via CUEDECK_SOURCE_DIR.
 */
class MediaLibrary
{
public:
  /** Varre a pasta (ex. assets/demo) e preenche a lista de entradas. */
  void scanDemoFolder(const juce::File& root);

  const std::vector<MediaEntry>& getEntries() const noexcept { return entries; }
  void clear() { entries.clear(); }

  /**
   * Resolve caminho relativo (assets/demo/...) via CUEDECK_SOURCE_DIR,
   * ou devolve o ficheiro absoluto se o caminho já o for.
   */
  static juce::File resolvePath(const juce::String& relativeOrAbsolute);

  /** Confirma que o ficheiro existe e que um decoder JUCE o abre. */
  static bool probeReadable(const juce::File& file, double& durationSec, juce::String& error);

private:
  std::vector<MediaEntry> entries;
};
}

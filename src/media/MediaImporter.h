#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::media
{
/**
 * Importa ficheiros de áudio para a pasta de média do projecto
 * ou para assets/demo/imported/ quando não há pasta de projecto.
 */
class MediaImporter
{
public:
  static juce::StringArray supportedExtensions();
  static bool isSupportedExtension(const juce::String& extension);

  /**
   * Copia source para projectMediaDir (se válido) ou assets/demo/imported/.
   * relativeOut: caminho relativo utilizável por MediaLibrary::resolvePath.
   */
  static bool importFile(const juce::File& source,
                         const juce::File& projectMediaDir,
                         juce::String& relativeOut,
                         juce::String& error);
};
}

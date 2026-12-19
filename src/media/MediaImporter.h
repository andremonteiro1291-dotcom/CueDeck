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
  /** Filtro para FileChooser / diálogos (ex. *.wav;*.mp3;…). */
  static juce::String fileChooserWildcard();

  /**
   * Copia source para projectMediaDir (se válido) ou assets/demo/imported/.
   * relativeOut: caminho relativo à pasta media do projecto.
   * absoluteOut (opcional): caminho absoluto do destino.
   */
  static bool importFile(const juce::File& source,
                         const juce::File& projectMediaDir,
                         juce::String& relativeOut,
                         juce::String& error,
                         juce::File* absoluteOut = nullptr,
                         bool moveInsteadOfCopy = false);

  /** Lista ficheiros de áudio suportados sob `folder` (recursivo). */
  static juce::StringArray collectAudioFilesInFolder(const juce::File& folder);
};
}

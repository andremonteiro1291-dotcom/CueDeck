#pragma once

#include "audio/AudioEditModel.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

namespace cuedeck::audio
{
/**
 * Renderiza uma AudioEditDocument para WAV temporário (PCM 24-bit preferido).
 * Seguro para chamar a partir de um worker — não usa a thread de áudio.
 */
class AudioEditCache
{
public:
  struct RenderRequest
  {
    juce::File sourceFile;
    AudioEditDocument document;
    juce::File outputFile;
    int bitsPerSample = 24;
  };

  /** Escreve o WAV editado. Devolve false e preenche error em falha. */
  static bool renderToWav(const RenderRequest& request, juce::String& error);

  /** Ficheiro temporário único sob AppData/temp (ou pasta do SO). */
  static juce::File makeTempWavPath(const juce::String& cueId, int revision);
};
}

#pragma once

#include "persistence/ProjectStore.h"

#include <juce_core/juce_core.h>

namespace cuedeck::media
{
struct RelinkResult
{
  int attempted = 0;
  int relinked = 0;
  int stillMissing = 0;
  juce::StringArray notes;
};

/**
 * Tenta religar cues Audio cujo ficheiro falta, procurando o mesmo nome
 * sob searchRoots. Não escolhe dispositivos. Não toca áudio.
 */
RelinkResult relinkMissingAudioByFileName(cuedeck::persistence::Project& project,
                                          const std::vector<juce::File>& searchRoots);
}

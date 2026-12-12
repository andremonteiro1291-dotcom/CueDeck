#pragma once

#include "persistence/ProjectStore.h"

#include <juce_core/juce_core.h>

#include <string>
#include <unordered_map>
#include <vector>

namespace cuedeck::audio
{
enum class PrefetchState
{
  Preparing,
  Ready,
  Unavailable
};

struct PrefetchEntry
{
  juce::String cueId;
  PrefetchState state = PrefetchState::Unavailable;
  juce::String detail;
};

/**
 * Marca as próximas 1–2 cues de áudio em standby como Preparing/Ready/Unavailable.
 * Sem I/O na thread de áudio — apenas metadados na message thread.
 */
class AudioPrefetchService
{
public:
  void updateStandby(const std::vector<cuedeck::persistence::CueDefinition>& cues,
                     int standbyIndex,
                     const juce::File& mediaRoot);

  PrefetchEntry statusFor(const juce::String& cueId) const;
  juce::String statusStringFor(const juce::String& cueId) const;

  static juce::String stateLabel(PrefetchState s);

private:
  std::unordered_map<std::string, PrefetchEntry> byId;
};
}

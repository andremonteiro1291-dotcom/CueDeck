#pragma once

#include "persistence/ProjectStore.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace cuedeck::cues
{
struct PlayRequest
{
  juce::String cueId;
  juce::String label;
  juce::String mediaPath;
  juce::String busId;
  double gainDb = 0.0;
  double fadeSec = 0.0;
  std::uint64_t generation = 0;
};

class CueScheduler
{
public:
  void setCues(std::vector<cuedeck::persistence::CueDefinition> cues);
  void selectByIndex(int index);
  void selectById(const juce::String& cueId);

  const cuedeck::persistence::CueDefinition* selectedCue() const;
  int selectedIndex() const noexcept { return selection; }

  /** GO: dispara a cue seleccionada e avança a selecção. Não pára outras. */
  std::optional<PlayRequest> go();

  /** Select nunca reproduz. */
  bool lastActionWasPlay() const noexcept { return lastWasPlay; }

  void invalidateGenerations();
  std::uint64_t currentGeneration() const noexcept { return generation; }

  int cueCount() const noexcept { return (int) cues.size(); }

private:
  std::vector<cuedeck::persistence::CueDefinition> cues;
  int selection = 0;
  std::uint64_t generation = 1;
  bool lastWasPlay = false;
};
}

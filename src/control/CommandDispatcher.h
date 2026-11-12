#pragma once

#include "audio/AudioEngine.h"
#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

namespace cuedeck::control
{
enum class Command
{
  Go,
  PauseAll,
  StopAll,
  Panic,
  SelectCue
};

class CommandDispatcher
{
public:
  void bind(cuedeck::cues::CueScheduler& scheduler,
            cuedeck::audio::AudioEngine& engine,
            cuedeck::persistence::ProjectStore& store);

  void dispatch(Command command);
  void selectCue(const juce::String& cueId);

  std::uint64_t lastPlayGeneration() const noexcept { return lastGeneration; }

private:
  cuedeck::cues::CueScheduler* scheduler = nullptr;
  cuedeck::audio::AudioEngine* engine = nullptr;
  cuedeck::persistence::ProjectStore* store = nullptr;
  std::uint64_t lastGeneration = 0;
};
}

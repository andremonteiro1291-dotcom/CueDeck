#include "control/CommandDispatcher.h"

namespace cuedeck::control
{
void CommandDispatcher::bind(cuedeck::cues::CueScheduler& s,
                             cuedeck::audio::AudioEngine& e,
                             cuedeck::persistence::ProjectStore& st)
{
  scheduler = &s;
  engine = &e;
  store = &st;
}

void CommandDispatcher::selectCue(const juce::String& cueId)
{
  if (scheduler == nullptr)
    return;
  scheduler->selectById(cueId);
  // Select ≠ Play: não chama engine.
}

void CommandDispatcher::dispatch(Command command)
{
  if (scheduler == nullptr || engine == nullptr)
    return;

  switch (command)
  {
    case Command::Go:
    {
      if (auto req = scheduler->go())
      {
        if (req->generation != scheduler->currentGeneration())
          break;

        lastGeneration = req->generation;
        const auto path = juce::File(CUEDECK_SOURCE_DIR).getChildFile(req->mediaPath);
        juce::String error;
        engine->playFile(path, req->busId, req->label.isNotEmpty() ? req->label : req->cueId, error);
      }
      break;
    }
    case Command::PauseAll:
      engine->pauseAll();
      break;
    case Command::StopAll:
      engine->stopAllWithFade(100);
      break;
    case Command::Panic:
      scheduler->invalidateGenerations();
      engine->panic();
      break;
    case Command::SelectCue:
      break;
  }

  juce::ignoreUnused(store);
}
}

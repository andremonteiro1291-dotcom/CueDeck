#include "control/CommandDispatcher.h"

#include "media/MediaLibrary.h"

#include <cmath>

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
        lastStopFadeSec = req->fadeSec;

        // A definição guardada no projecto é a fonte do ficheiro. O scheduler
        // pode estar uma cópia atrás depois de importar.
        if (store != nullptr)
        {
          for (const auto& cue : store->getProject().cues)
          {
            if (cue.id == req->cueId)
            {
              req->mediaPath = cue.mediaPath;
              req->gainDb = cue.gainDb;
              req->fadeSec = cue.fadeSec;
              if (! cue.busSends.empty())
                req->busId = cue.busSends.front().busId;
              break;
            }
          }
        }

        auto path = juce::File(req->mediaPath);
        if (! path.existsAsFile())
          path = cuedeck::media::MediaLibrary::resolvePath(req->mediaPath);
        if (! path.existsAsFile())
        {
          lastError = "Ficheiro em falta: " + req->mediaPath;
          break;
        }

        juce::String error;
        const auto& label = req->label.isNotEmpty() ? req->label : req->cueId;
        if (! engine->playFile(path, req->busId, label, req->gainDb, req->cueId, error))
          lastError = error.isNotEmpty() ? error : juce::String("Falha ao reproduzir o ficheiro.");
        else
          lastError.clear();
      }
      break;
    }
    case Command::PauseAll:
      engine->pauseAll();
      break;
    case Command::StopAll:
    {
      const int fadeMs = lastStopFadeSec > 0.0
                           ? juce::jmax(1, (int) std::lround(lastStopFadeSec * 1000.0))
                           : 100;
      engine->stopAllWithFade(fadeMs);
      break;
    }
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

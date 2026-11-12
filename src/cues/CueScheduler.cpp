#include "cues/CueScheduler.h"

namespace cuedeck::cues
{
void CueScheduler::setCues(std::vector<cuedeck::persistence::CueDefinition> next)
{
  cues = std::move(next);
  selection = cues.empty() ? -1 : 0;
  lastWasPlay = false;
}

void CueScheduler::selectByIndex(int index)
{
  if (index < 0 || index >= (int) cues.size())
    return;
  selection = index;
  lastWasPlay = false;
}

void CueScheduler::selectById(const juce::String& cueId)
{
  for (int i = 0; i < (int) cues.size(); ++i)
  {
    if (cues[(size_t) i].id == cueId)
    {
      selection = i;
      lastWasPlay = false;
      return;
    }
  }
}

const cuedeck::persistence::CueDefinition* CueScheduler::selectedCue() const
{
  if (selection < 0 || selection >= (int) cues.size())
    return nullptr;
  return &cues[(size_t) selection];
}

std::optional<PlayRequest> CueScheduler::go()
{
  const auto* cue = selectedCue();
  if (cue == nullptr)
    return std::nullopt;

  PlayRequest req;
  req.cueId = cue->id;
  req.label = cue->number + " — " + cue->name;
  req.mediaPath = cue->mediaPath;
  req.busId = cue->busSends.empty() ? "bus.pa" : cue->busSends.front().busId;
  req.gainDb = cue->gainDb;
  req.fadeSec = cue->fadeSec;
  req.generation = generation;
  lastWasPlay = true;

  // Avança selecção sem parar cues activas (regra documentada).
  if (selection + 1 < (int) cues.size())
    ++selection;
  else
    selection = (int) cues.size() - 1;

  return req;
}

void CueScheduler::invalidateGenerations()
{
  ++generation;
  lastWasPlay = false;
}
}

#include "cues/CueScheduler.h"
#include "app/Utf8.h"

namespace cuedeck::cues
{
namespace
{
bool cueRunsWithoutMedia(const juce::String& type)
{
  return type.equalsIgnoreCase("Wait")
      || type.equalsIgnoreCase("Marker")
      || type.equalsIgnoreCase("Note")
      || type.equalsIgnoreCase("Marker/Note");
}

juce::String canonicalTransition(const juce::String& key)
{
  if (key.equalsIgnoreCase("AutoContinue")
      || key.equalsIgnoreCase("Auto-Continue")
      || key.equalsIgnoreCase("Auto-continua"))
    return "AutoContinue";

  if (key.equalsIgnoreCase("AutoFollow")
      || key.equalsIgnoreCase("Auto-Follow")
      || key.equalsIgnoreCase("Auto-segue")
      || key.equalsIgnoreCase("Follow"))
    return "AutoFollow";

  return "Manual";
}
}

void CueScheduler::setCues(std::vector<cuedeck::persistence::CueDefinition> next)
{
  juce::String keepStandbyId;
  juce::String keepSelectionId;
  if (selection >= 0 && selection < (int) cues.size())
    keepSelectionId = cues[(size_t) selection].id;
  if (standby >= 0 && standby < (int) cues.size())
    keepStandbyId = cues[(size_t) standby].id;

  cues = std::move(next);
  // Preservar seleção e standby por ID ao editar ou reordenar.
  selection = cues.empty() ? -1 : 0;
  standby = cues.empty() ? -1 : 0;
  for (int i = 0; i < (int) cues.size(); ++i)
    if (cues[(size_t) i].id == keepSelectionId)
    {
      selection = i;
      break;
    }

  if (keepStandbyId.isNotEmpty())
  {
    for (int i = 0; i < (int) cues.size(); ++i)
    {
      if (cues[(size_t) i].id == keepStandbyId)
      {
        standby = i;
        break;
      }
    }
  }

  lastWasPlay = false;
}

void CueScheduler::selectByIndex(int index)
{
  if (index < 0 || index >= (int) cues.size())
    return;
  // A selecção do inspector não move a standby.
  selection = index;
  lastWasPlay = false;
}

void CueScheduler::selectById(const juce::String& cueId)
{
  for (int i = 0; i < (int) cues.size(); ++i)
  {
    if (cues[(size_t) i].id == cueId)
    {
      // A selecção do inspector não move a standby.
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

const cuedeck::persistence::CueDefinition* CueScheduler::standbyCue() const
{
  if (standby < 0 || standby >= (int) cues.size())
    return nullptr;
  return &cues[(size_t) standby];
}

bool CueScheduler::armStandbyByNumber(const juce::String& cueNumber)
{
  const auto want = cueNumber.trim();
  if (want.isEmpty())
    return false;
  for (int i = 0; i < (int) cues.size(); ++i)
  {
    if (cues[(size_t) i].number.trim() == want)
    {
      standby = i;
      return true;
    }
  }
  return false;
}

bool CueScheduler::armStandbyById(const juce::String& cueId)
{
  if (cueId.isEmpty())
    return false;
  for (int i = 0; i < (int) cues.size(); ++i)
  {
    if (cues[(size_t) i].id == cueId)
    {
      standby = i;
      return true;
    }
  }
  return false;
}

void CueScheduler::armStandby(int index)
{
  if (index < 0 || index >= (int) cues.size())
    return;
  standby = index;
}

bool CueScheduler::cueEligible(int index) const noexcept
{
  return index >= 0 && index < (int) cues.size() && cues[(size_t) index].enabled;
}

int CueScheduler::nextEligibleStandby(int from) const
{
  for (int i = from + 1; i < (int) cues.size(); ++i)
    if (cueEligible(i))
      return i;
  return -1;
}

int CueScheduler::previousEligibleStandby(int from) const
{
  for (int i = from - 1; i >= 0; --i)
    if (cueEligible(i))
      return i;
  return -1;
}

bool CueScheduler::ensureStandbyEligible()
{
  if (standby < 0 || cues.empty())
    return false;
  if (cueEligible(standby))
    return true;
  const int next = nextEligibleStandby(standby);
  if (next < 0)
    return false;
  standby = next;
  return true;
}

void CueScheduler::nudgeStandby(int delta)
{
  if (cues.empty() || standby < 0 || delta == 0)
    return;
  const int next = delta > 0 ? nextEligibleStandby(standby) : previousEligibleStandby(standby);
  if (next < 0)
    return;
  standby = next;
}

void CueScheduler::advanceStandby()
{
  if (standby < 0)
    return;
  const int next = nextEligibleStandby(standby);
  if (next >= 0)
    standby = next;
}

std::optional<PlayRequest> CueScheduler::go()
{
  if (! ensureStandbyEligible())
    return std::nullopt;

  const auto* cue = standbyCue();
  if (cue == nullptr)
    return std::nullopt;

  const bool isWait = cue->type.equalsIgnoreCase("Wait");
  const bool withoutMedia = cueRunsWithoutMedia(cue->type);
  const bool isGroup = cue->type.equalsIgnoreCase("Group");
  const bool isPlaylist = cue->type.equalsIgnoreCase("Playlist");
  if (isGroup || isPlaylist)
  {
    if (cue->childCueIds.empty())
      return std::nullopt;
  }
  else if (isWait)
  {
    // Duração negativa: cue partida. Zero é espera nula e pode seguir no mesmo GO.
    if (cue->durationSec < 0.0)
      return std::nullopt;
  }
  else if (! withoutMedia && cue->mediaPath.isEmpty())
  {
    return std::nullopt;
  }

  PlayRequest req;
  req.cueId = cue->id;
  req.label = cue->number + cuedeck::u8s(u8" — ") + cue->name;
  req.mediaPath = cue->mediaPath;
  req.busId = cue->busSends.empty() ? "bus.pa" : cue->busSends.front().busId;
  req.gainDb = cue->gainDb;
  req.fadeSec = cue->fadeSec;
  req.startSec = cue->startSec;
  req.endSec = cue->endSec;
  req.fadeInSec = cue->fadeInSec;
  req.loop = cue->loop;
  const bool groupWaitsForChildren = isGroup
                                     && canonicalTransition(cue->transition) == "AutoFollow";
  req.transition = (isPlaylist || (isGroup && ! groupWaitsForChildren))
                     ? juce::String("Manual")
                     : canonicalTransition(cue->transition);
  req.generation = generation;
  lastWasPlay = true;

  // Playlist e Group Manual/AutoContinue avançam uma vez.
  // Group AutoFollow fica na standby até o último filho acabar sozinho.
  // Wait AutoFollow fica na standby até o motor contar a duração.
  // Marker/Note avançam já. No áudio, AutoFollow espera o fim da região.
  if (isPlaylist || (isGroup && ! groupWaitsForChildren))
    advanceStandby();
  else if (isWait)
  {
    if (req.transition != "AutoFollow")
      advanceStandby();
  }
  else if (withoutMedia || req.transition != "AutoFollow")
  {
    advanceStandby();
  }

  return req;
}

void CueScheduler::invalidateGenerations()
{
  ++generation;
  lastWasPlay = false;
}
}

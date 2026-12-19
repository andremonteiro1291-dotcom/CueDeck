#include "control/CommandDispatcher.h"
#include "control/GoCrossfade.h"
#include "control/GoDebounce.h"
#include "control/MidiSendParser.h"

#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"
#include "media/MediaLibrary.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
bool isAutoFollowTransition(const juce::String& key)
{
  return key.equalsIgnoreCase("AutoFollow")
      || key.equalsIgnoreCase("Auto-Follow")
      || key.equalsIgnoreCase("Auto-segue")
      || key.equalsIgnoreCase("Follow");
}

juce::String canonicalTransition(const juce::String& key)
{
  if (key.equalsIgnoreCase("AutoContinue")
      || key.equalsIgnoreCase("Auto-Continue")
      || key.equalsIgnoreCase("Auto-continua")
      || key.equalsIgnoreCase("Continue"))
    return "AutoContinue";
  if (isAutoFollowTransition(key))
    return "AutoFollow";
  if (key.equalsIgnoreCase("Time") || key.equalsIgnoreCase("TIME")
      || key.equalsIgnoreCase("AutoTime"))
    return "Time";
  return "Manual";
}

bool isDeferredCueType(const juce::String& type)
{
  return type.equalsIgnoreCase("Group")
      || type.equalsIgnoreCase("Playlist");
}

bool cueRunsWithoutMedia(const juce::String& type)
{
  return type.equalsIgnoreCase("Wait")
      || type.equalsIgnoreCase("Marker")
      || type.equalsIgnoreCase("Note")
      || type.equalsIgnoreCase("Marker/Note")
      || type.equalsIgnoreCase("MidiSend")
      || type.equalsIgnoreCase("Timecode")
      || type.equalsIgnoreCase("Snapshot")
      || type.equalsIgnoreCase("Recall")
      || type.equalsIgnoreCase("SnapshotRecall")
      || type.equalsIgnoreCase("OscSend");
}

std::optional<cuedeck::sync::TimecodeFrame> parseTimecodePath(const juce::String& path, int defaultRate)
{
  // HH:MM:SS:FF ou HH:MM:SS;FF
  auto parts = juce::StringArray::fromTokens(path, ":;", "");
  parts.removeEmptyStrings();
  if (parts.size() < 4)
    return std::nullopt;
  cuedeck::sync::TimecodeFrame f;
  f.hours = parts[0].getIntValue();
  f.minutes = parts[1].getIntValue();
  f.seconds = parts[2].getIntValue();
  f.frames = parts[3].getIntValue();
  f.frameRate = defaultRate > 0 ? defaultRate : 25;
  if (f.hours < 0 || f.minutes < 0 || f.minutes > 59 || f.seconds < 0 || f.seconds > 59
      || f.frames < 0)
    return std::nullopt;
  return f;
}

enum class TransportCue
{
  None,
  Stop,
  Pause,
  Resume,
  Fade
};

TransportCue transportCue(const juce::String& type)
{
  if (type.equalsIgnoreCase("Stop"))
    return TransportCue::Stop;
  if (type.equalsIgnoreCase("Pause"))
    return TransportCue::Pause;
  if (type.equalsIgnoreCase("Resume"))
    return TransportCue::Resume;
  if (type.equalsIgnoreCase("Fade"))
    return TransportCue::Fade;
  return TransportCue::None;
}

bool cueDoesNotPlayFile(const juce::String& type)
{
  return cueRunsWithoutMedia(type) || transportCue(type) != TransportCue::None;
}

struct ChildLaunch
{
  juce::File path;
  juce::String busId;
  juce::String label;
  juce::String cueId;
  double gainDb = 0.0;
  cuedeck::audio::PlayRegion region;
};

const cuedeck::persistence::CueDefinition* findProjectCue(cuedeck::persistence::ProjectStore* store,
                                                         const juce::String& id)
{
  if (store == nullptr || id.isEmpty())
    return nullptr;
  for (const auto& cue : store->getProject().cues)
    if (cue.id == id)
      return &cue;
  return nullptr;
}

bool prepareAudioChild(const cuedeck::persistence::CueDefinition& child,
                       ChildLaunch& launch,
                       juce::String& error,
                       const juce::String& prefix)
{
  const auto displayName = child.name.isNotEmpty() ? child.name : child.id;
  if (child.mediaPath.isEmpty())
  {
    error = prefix + displayName + cuedeck::u8s(u8" não tem ficheiro.");
    return false;
  }

  auto path = juce::File(child.mediaPath);
  if (! path.existsAsFile())
    path = cuedeck::media::MediaLibrary::resolvePath(child.mediaPath);
  if (! path.existsAsFile())
  {
    error = prefix + cuedeck::u8s(u8"ficheiro em falta em ") + displayName
            + " (" + child.mediaPath + ").";
    return false;
  }

  launch.path = path;
  launch.busId = child.busSends.empty() ? "bus.pa" : child.busSends.front().busId;
  launch.label = child.number + cuedeck::u8s(u8" — ") + child.name;
  launch.cueId = child.id;
  launch.gainDb = child.gainDb;
  launch.region.startSec = child.startSec;
  launch.region.endSec = child.endSec;
  launch.region.fadeInSec = child.fadeInSec;
  launch.region.fadeOutSec = child.fadeOutSec > 0.0 ? child.fadeOutSec : child.fadeSec;
  launch.region.loop = child.loop;
  return true;
}
}

namespace cuedeck::control
{
bool CommandDispatcher::playAudio(const juce::File& file, const juce::String& busId,
                                  const juce::String& label, double gainDb,
                                  const juce::String& cueId,
                                  const cuedeck::audio::PlayRegion& region, juce::String& error)
{
  if (const auto* cue = findProjectCue(store, cueId))
  {
    // Ganho da cue (slider) + trim de normalização — sempre no voiceGain.
    // Os busSends são só routing/nível relativo; NÃO cancelar o ganho manual.
    const double effectiveGain = cue->gainDb + cue->normalizeOffsetDb;
    if (! cue->busSends.empty())
      return engine->playFileToOutputs(file, cue->busSends, label, effectiveGain, cueId, region, error);
    return engine->playFile(file, busId, label, effectiveGain, cueId, region, error);
  }
  return engine->playFile(file, busId, label, gainDb, cueId, region, error);
}

CommandDispatcher::~CommandDispatcher()
{
  if (engine != nullptr)
    engine->setNaturalEndHandler(nullptr);
}

void CommandDispatcher::bind(cuedeck::cues::CueScheduler& s,
                             cuedeck::audio::AudioEngine& e,
                             cuedeck::persistence::ProjectStore& st)
{
  if (engine != nullptr && engine != &e)
    engine->setNaturalEndHandler(nullptr);

  scheduler = &s;
  engine = &e;
  store = &st;
  engine->setNaturalEndHandler([this](const juce::String& cueId)
  {
    onVoiceEndedNaturally(cueId);
  });
}

void CommandDispatcher::selectCue(const juce::String& cueId)
{
  if (scheduler == nullptr)
    return;
  scheduler->selectById(cueId);
  // Select ≠ Play: não chama engine.
}

void CommandDispatcher::stopCue(const juce::String& cueId)
{
  juce::String group;
  for (const auto& arm : followArms)
    if (arm.cueId == cueId) group = arm.groupId;
  followArms.erase(std::remove_if(followArms.begin(), followArms.end(), [&](const auto& arm)
    { return arm.cueId == cueId || (group.isNotEmpty() && arm.groupId == group); }), followArms.end());
  if (playlistChain && playlistChain->currentChildId == cueId) playlistChain.reset();
  if (groupSequentialChain && groupSequentialChain->currentChildId == cueId) groupSequentialChain.reset();
  if (engine != nullptr) engine->stopCue(cueId);
}

bool CommandDispatcher::playCueIndependent(const juce::String& cueId, juce::String& error)
{
  error.clear();
  if (engine == nullptr || store == nullptr)
  {
    error = cuedeck::u8s(u8"Motor ou projecto indisponível.");
    return false;
  }
  if (engine->isPanicked())
  {
    error = cuedeck::u8s(u8"PANIC activo. Rearme antes de Play.");
    return false;
  }
  if (cueId.isEmpty())
  {
    error = cuedeck::u8s(u8"Sem cue activa para Play.");
    return false;
  }

  const auto* cue = findProjectCue(store, cueId);
  if (cue == nullptr)
  {
    error = cuedeck::u8s(u8"Cue inexistente.");
    return false;
  }

  // Play independente só para áudio com ficheiro (não avança standby nem AutoFollow).
  if (cueDoesNotPlayFile(cue->type) || isDeferredCueType(cue->type)
      || cue->type.equalsIgnoreCase("Group") || cue->type.equalsIgnoreCase("Playlist"))
  {
    error = cuedeck::u8s(u8"Play aplica-se apenas a cues de áudio.");
    return false;
  }

  for (const auto& voice : engine->getVoiceSnapshots())
  {
    if (voice.cueId == cueId)
    {
      engine->pauseResumeCue(cueId);
      lastError.clear();
      return true;
    }
  }

  ChildLaunch launch;
  if (! prepareAudioChild(*cue, launch, error, cuedeck::u8s(u8"Play: ")))
  {
    lastError = error;
    return false;
  }

  if (hasRehearsalOverride && rehearsalOverrideCueId == cueId)
  {
    launch.region.startSec = rehearsalOverrideSec;
    clearRehearsalStartOverride();
  }

  if (! playAudio(launch.path, launch.busId, launch.label, launch.gainDb, launch.cueId,
                  launch.region, error))
  {
    lastError = error;
    return false;
  }

  lastError.clear();
  return true;
}

bool CommandDispatcher::acceptGoDebounce()
{
  const auto now = (std::int64_t) juce::Time::getMillisecondCounterHiRes();
  if (! shouldAcceptGo(now, lastGoAcceptedMs, goDebounceMs))
    return false;
  lastGoAcceptedMs = now;
  return true;
}

void CommandDispatcher::applyStopPreviousOnGo(const juce::String& newCueId,
                                             double newFadeInSec,
                                             double& effectiveFadeInSec)
{
  if (engine == nullptr || store == nullptr)
    return;

  auto isProjectListCue = [this](const juce::String& id) -> bool
  {
    if (id.isEmpty() || store == nullptr)
      return false;
    for (const auto& cue : store->getProject().cues)
      if (cue.id == id)
        return true;
    return false;
  };

  struct PlayingListVoice
  {
    juce::String cueId;
    double fadeOutSec = 0.0;
  };

  std::vector<PlayingListVoice> toStop;
  for (const auto& snap : engine->getVoiceSnapshots())
  {
    if (! snap.playing || snap.cueId.isEmpty() || snap.cueId == newCueId)
      continue;
    if (! isProjectListCue(snap.cueId))
      continue; // pads (pad:N), preview e ids externos ficam a tocar

    PlayingListVoice item;
    item.cueId = snap.cueId;
    item.fadeOutSec = 0.0;
    if (const auto* def = findProjectCue(store, snap.cueId))
      item.fadeOutSec = def->fadeOutSec > 0.0 ? def->fadeOutSec : def->fadeSec;
    toStop.push_back(item);
  }

  if (toStop.empty())
  {
    effectiveFadeInSec = newFadeInSec;
    return;
  }

  std::vector<double> outs;
  outs.reserve(toStop.size());
  for (const auto& item : toStop)
    outs.push_back(item.fadeOutSec);

  const auto plan = computeCrossfadeTimes(newFadeInSec, outs);
  effectiveFadeInSec = plan.newFadeInSec;

  for (size_t i = 0; i < toStop.size(); ++i)
  {
    const double outSec = plan.immediate ? 0.0
                                         : (i < plan.previousOutSecs.size() ? plan.previousOutSecs[i] : 0.0);
    engine->fadeOutAndStopCue(toStop[i].cueId, outSec);
  }
}

void CommandDispatcher::setRehearsalStartOverride(const juce::String& cueId, double timeSec)
{
  rehearsalOverrideCueId = cueId;
  rehearsalOverrideSec = juce::jmax(0.0, timeSec);
  hasRehearsalOverride = cueId.isNotEmpty();
}

void CommandDispatcher::clearRehearsalStartOverride() noexcept
{
  hasRehearsalOverride = false;
  rehearsalOverrideCueId = {};
  rehearsalOverrideSec = 0.0;
}

void CommandDispatcher::rememberManualGoLaunch(const std::vector<juce::String>& cueIds,
                                               const juce::String& standbyRestoreId)
{
  if (cueIds.empty())
    return;
  LastManualGo g;
  g.generation = lastGeneration;
  g.cueIds = cueIds;
  g.standbyRestoreId = standbyRestoreId.isNotEmpty() ? standbyRestoreId : cueIds.front();
  lastManualGo = std::move(g);
}

bool CommandDispatcher::correctLastGo(juce::String& error)
{
  if (scheduler == nullptr || engine == nullptr)
  {
    error = cuedeck::u8s(u8"Dispatcher sem motor.");
    return false;
  }
  if (! lastManualGo.has_value() || lastManualGo->cueIds.empty())
  {
    error = cuedeck::u8s(u8"Não há GO manual para corrigir.");
    return false;
  }

  followArms.clear();
  entryDelayArms.clear();
  playlistChain.reset();
  groupSequentialChain.reset();

  for (const auto& id : lastManualGo->cueIds)
    engine->stopCue(id);

  const auto restoreId = lastManualGo->standbyRestoreId;
  lastManualGo.reset();
  clearRehearsalStartOverride();

  if (restoreId.isNotEmpty())
    scheduler->armStandbyById(restoreId);

  lastError.clear();
  error.clear();
  return true;
}

void CommandDispatcher::dispatch(Command command)
{
  if (scheduler == nullptr || engine == nullptr)
    return;

  switch (command)
  {
    case Command::Go:
      // Porta única: teclado, MIDI, MSC e remoto passam aqui.
      if (! acceptGoDebounce())
        return;
      // A standby é a única cue deste GO. AutoFollow não arranca já:
      // o motor avisa quando a região acaba sozinha e aí parte a seguinte.
      fireStandbyCue();
      break;
    case Command::PauseAll:
      engine->pauseAll();
      break;
    case Command::StopAll:
    {
      followArms.clear();
      entryDelayArms.clear();
      playlistChain.reset();
      groupSequentialChain.reset();
      lastManualGo.reset();
      clearRehearsalStartOverride();
      engine->cancelAllWaits();
      double fadeSec = lastStopFadeSec;
      if (fadeSec <= 0.0 && store != nullptr)
        fadeSec = store->getProject().stopAllFadeSec;
      if (fadeSec <= 0.0)
        fadeSec = 0.1;
      const int fadeMs = juce::jmax(1, (int) std::lround(fadeSec * 1000.0));
      engine->stopAllWithFade(fadeMs);
      break;
    }
    case Command::Panic:
      followArms.clear();
      entryDelayArms.clear();
      playlistChain.reset();
      groupSequentialChain.reset();
      lastManualGo.reset();
      clearRehearsalStartOverride();
      scheduler->invalidateGenerations();
      engine->cancelAllWaits();
      engine->panic();
      break;
    case Command::SelectCue:
      break;
    case Command::CorrectLastGo:
    {
      juce::String err;
      if (! correctLastGo(err) && err.isNotEmpty())
        lastError = err;
      break;
    }
  }

}

void CommandDispatcher::fireStandbyCue(int autoContinueDepth)
{
  if (scheduler == nullptr || engine == nullptr)
    return;

  if (! scheduler->ensureStandbyEligible())
  {
    lastError = cuedeck::u8s(u8"Nenhuma cue activa em standby.");
    cuedeck::diagnostics::DebugTrace::log(
      cuedeck::diagnostics::DebugCategory::AudioEngine, lastError);
    return;
  }

  const auto* standby = scheduler->standbyCue();
  if (standby == nullptr)
    return;

  if (! timecodeEnabled && standby->type.equalsIgnoreCase("Timecode"))
  {
    lastError = cuedeck::u8s(u8"LTC / MTC desativados a pedido do operador.");
    return;
  }

  const auto cueId = standby->id;
  // GO manual (ou Continue/TIME 0) nesta cue: cancela atraso TIME pendente.
  engine->cancelWait(cueId);
  clearEntryDelayArm(cueId);
  const auto cueLabel = standby->number + cuedeck::u8s(u8" — ") + standby->name;
  const auto schedulerPath = standby->mediaPath;
  const auto rawTransition = standby->transition;
  juce::String playedTransition = canonicalTransition(rawTransition);

  juce::String mediaPath = schedulerPath;
  juce::String busId = standby->busSends.empty() ? "bus.pa" : standby->busSends.front().busId;
  bool hasBusTarget = ! standby->busSends.empty();
  double gainDb = standby->gainDb;
  double fadeSec = standby->fadeSec;
  double startSec = standby->startSec;
  double endSec = standby->endSec;
  double fadeInSec = standby->fadeInSec;
  double fadeOutSec = standby->fadeOutSec > 0.0 ? standby->fadeOutSec : standby->fadeSec;
  bool regionLoop = standby->loop;
  bool stopPreviousOnGo = standby->stopPreviousOnGo;
  juce::String cueType = standby->type;
  std::vector<juce::String> childCueIds = standby->childCueIds;
  juce::String groupMode = standby->groupMode.isNotEmpty() ? standby->groupMode : juce::String("Parallel");
  double durationSec = standby->durationSec;

  // A definição guardada no projecto é a fonte do ficheiro. O scheduler
  // pode estar uma cópia atrás depois de importar.
  if (store != nullptr)
  {
    for (const auto& cue : store->getProject().cues)
    {
      if (cue.id != cueId)
        continue;
      mediaPath = cue.mediaPath;
      gainDb = cue.gainDb + cue.normalizeOffsetDb;
      fadeSec = cue.fadeSec;
      startSec = cue.startSec;
      endSec = cue.endSec;
      fadeInSec = cue.fadeInSec;
      fadeOutSec = cue.fadeOutSec > 0.0 ? cue.fadeOutSec : cue.fadeSec;
      regionLoop = cue.loop;
      stopPreviousOnGo = cue.stopPreviousOnGo;
      playedTransition = canonicalTransition(cue.transition);
      cueType = cue.type;
      childCueIds = cue.childCueIds;
      if (cue.groupMode.isNotEmpty())
        groupMode = cue.groupMode;
      durationSec = cue.durationSec;
      hasBusTarget = ! cue.busSends.empty();
      if (hasBusTarget)
      {
        busId = cue.busSends.front().busId;
        if (cueType.equalsIgnoreCase("Fade"))
          gainDb = cue.busSends.front().gainDb;
      }
      break;
    }
  }

  // Wait: duração na audio thread. Negativa = partida. Auto-segue arma a espera.
  if (cueType.equalsIgnoreCase("Wait"))
  {
    if (durationSec < 0.0)
    {
      lastError = cuedeck::u8s(u8"A Wait tem duração inválida.");
      return;
    }

    const int indexBefore = scheduler->standbyIndex();
    auto req = scheduler->go();
    if (! req.has_value())
    {
      lastError = cuedeck::u8s(u8"A Wait tem duração inválida.");
      return;
    }
    if (req->generation != scheduler->currentGeneration())
    {
      scheduler->armStandby(indexBefore);
      return;
    }

    lastGeneration = req->generation;
    lastError.clear();
    engine->armWait(cueId, durationSec);
    if (autoContinueDepth == 0)
      rememberManualGoLaunch({ cueId });
    // Entrada da próxima: Continue no mesmo GO; Follow quando a Wait acabar.
    armNextEntryAfterFire(cueId, false, req->generation, autoContinueDepth, false);
    return;
  }

  // Marker, Note, MidiSend, Fade, Stop, Pause e Resume não abrem ficheiro.
  if (cueDoesNotPlayFile(cueType))
  {
    const int indexBefore = scheduler->standbyIndex();
    auto req = scheduler->go();
    if (req.has_value() && req->generation != scheduler->currentGeneration())
    {
      scheduler->armStandby(indexBefore);
      return;
    }
    if (scheduler->standbyIndex() == indexBefore && indexBefore + 1 < scheduler->cueCount())
      scheduler->armStandby(indexBefore + 1);

    if (cueType.equalsIgnoreCase("MidiSend"))
    {
      if (auto msg = cuedeck::control::parseMidiSendPath(mediaPath))
      {
        if (onMidiSendMessage)
          onMidiSendMessage(*msg);
        lastError.clear();
      }
      else
      {
        lastError = cuedeck::u8s(u8"MidiSend: mediaPath inválido (ex. note/36/1/100 ou cc/16/1/127).");
      }
      if (req.has_value())
        armNextEntryAfterFire(cueId, false, req->generation, autoContinueDepth, true);
      return;
    }

    if (cueType.equalsIgnoreCase("Timecode"))
    {
      if (auto frame = parseTimecodePath(mediaPath, 25))
      {
        if (onTimecodeCue)
          onTimecodeCue(*frame);
        lastError.clear();
      }
      else
      {
        lastError = cuedeck::u8s(u8"Timecode: mediaPath inválido (ex. 01:00:00:00).");
      }
      if (req.has_value())
        armNextEntryAfterFire(cueId, false, req->generation, autoContinueDepth, true);
      return;
    }

    if (cueType.equalsIgnoreCase("Snapshot")
        || cueType.equalsIgnoreCase("Recall")
        || cueType.equalsIgnoreCase("SnapshotRecall"))
    {
      juce::String snapError;
      const bool ok = onSnapshotRecall && onSnapshotRecall(mediaPath, snapError);
      if (ok)
        lastError.clear();
      else
        lastError = snapError.isNotEmpty()
                      ? snapError
                      : cuedeck::u8s(u8"Snapshot em falta ou recall sem handler (só gains de bus nesta fase).");
      if (req.has_value())
        armNextEntryAfterFire(cueId, false, req->generation, autoContinueDepth, true);
      return;
    }

    if (cueType.equalsIgnoreCase("OscSend"))
    {
      lastError = cuedeck::u8s(
        u8"OSC Send ainda não implementado (ver praticas-osc.md). A cue avançou sem rede.");
      if (req.has_value())
        armNextEntryAfterFire(cueId, false, req->generation, autoContinueDepth, true);
      return;
    }

    const auto action = transportCue(cueType);
    if (action == TransportCue::Stop)
    {
      followArms.clear();
      entryDelayArms.clear();
      engine->cancelAllWaits();
      const double fade = fadeOutSec > 0.0 ? fadeOutSec : fadeSec;
      const int fadeMs = fade > 0.0 ? juce::jmax(1, (int) std::lround(fade * 1000.0)) : 1;
      if (fade > 0.0)
        lastStopFadeSec = fade;
      engine->stopAllWithFade(fadeMs);
    }
    else if (action == TransportCue::Pause)
    {
      engine->pauseAll();
    }
    else if (action == TransportCue::Resume)
    {
      engine->resumeAll();
    }
    else if (action == TransportCue::Fade && hasBusTarget && busId.isNotEmpty())
    {
      // Rampa ao vivo do bus. A definição do Project.buses não é reescrita aqui.
      const double fade = fadeOutSec > 0.0 ? fadeOutSec : fadeSec;
      if (const auto* cue = findProjectCue(store, cueId))
      {
        for (const auto& send : cue->busSends) engine->fadeBusGainDb(send.busId, send.gainDb, fade);
      }
      else
        engine->fadeBusGainDb(busId, gainDb, fade);
    }
    else if (action == TransportCue::Fade)
    {
      lastError = cuedeck::u8s(u8"Fade precisa de busSends com busId e gainDb alvo.");
    }

    if (req.has_value())
    {
      lastGeneration = req->generation;
      // Marker/Note/Stop/… são instantâneos → Follow da próxima = Continue.
      armNextEntryAfterFire(cueId, false, req->generation, autoContinueDepth, true);
    }
    lastError.clear();
    return;
  }

  if (cueType.equalsIgnoreCase("Group"))
  {
    if (groupMode.equalsIgnoreCase("Stems"))
    {
      lastError = cuedeck::u8s(u8"Stems ainda não têm cursor único no motor. O GO não toca.");
      return;
    }
    const int groupIndex = scheduler->standbyIndex();
    if (groupMode.equalsIgnoreCase("Sequential"))
      fireSequentialGroup(childCueIds, groupIndex);
    else
      fireParallelGroup(childCueIds, groupIndex, cueId, playedTransition);
    return;
  }

  if (cueType.equalsIgnoreCase("Playlist"))
  {
    firePlaylist(childCueIds, scheduler->standbyIndex());
    return;
  }

  // Sem ficheiro, ou com o ficheiro em falta, o GO fica mudo e a standby não se mexe.
  if (mediaPath.isEmpty())
  {
    lastError = cuedeck::u8s(u8"A cue em standby não tem ficheiro.");
    return;
  }

  auto path = juce::File(mediaPath);
  if (! path.existsAsFile())
    path = cuedeck::media::MediaLibrary::resolvePath(mediaPath);
  if (! path.existsAsFile())
  {
    lastError = cuedeck::u8s(u8"Ficheiro em falta: ") + mediaPath;
    return;
  }

  const int indexBefore = scheduler->standbyIndex();
  std::optional<cuedeck::cues::PlayRequest> req;

  if (schedulerPath.isNotEmpty())
  {
    req = scheduler->go();
    if (! req.has_value())
    {
      lastError = cuedeck::u8s(u8"A cue em standby não tem ficheiro.");
      return;
    }

    if (req->generation != scheduler->currentGeneration())
    {
      scheduler->armStandby(indexBefore);
      return;
    }
  }
  else
  {
    // A cópia do scheduler não tem caminho; o projecto tem um ficheiro válido.
    cuedeck::cues::PlayRequest built;
    built.cueId = cueId;
    built.label = cueLabel;
    built.transition = canonicalTransition(rawTransition);
    built.generation = scheduler->currentGeneration();
    req = built;
    if (built.transition != "AutoFollow" && indexBefore + 1 < scheduler->cueCount())
      scheduler->armStandby(indexBefore + 1);
  }

  req->mediaPath = mediaPath;
  req->busId = busId;
  req->gainDb = gainDb;
  req->fadeSec = fadeSec;
  req->startSec = startSec;
  req->endSec = endSec;
  req->fadeInSec = fadeInSec;
  req->loop = regionLoop;

  if (hasRehearsalOverride && rehearsalOverrideCueId == cueId)
  {
    req->startSec = rehearsalOverrideSec;
    clearRehearsalStartOverride();
  }

  double effectiveFadeIn = fadeInSec;
  if (stopPreviousOnGo)
    applyStopPreviousOnGo(req->cueId, fadeInSec, effectiveFadeIn);
  req->fadeInSec = effectiveFadeIn;

  cuedeck::audio::PlayRegion region;
  region.startSec = req->startSec;
  region.endSec = req->endSec;
  region.fadeInSec = req->fadeInSec;
  region.fadeOutSec = fadeOutSec;
  region.loop = req->loop;

  juce::String error;
  const auto& label = req->label.isNotEmpty() ? req->label : req->cueId;
  if (! playAudio(path, req->busId, label, req->gainDb, req->cueId, region, error))
  {
    scheduler->armStandby(indexBefore);
    lastError = error.isNotEmpty() ? error : cuedeck::u8s(u8"Não foi possível reproduzir o ficheiro.");
    cuedeck::diagnostics::DebugTrace::log(
      cuedeck::diagnostics::DebugCategory::AudioEngine, lastError);
    return;
  }

  lastGeneration = req->generation;
  lastStopFadeSec = req->fadeSec;
  lastError.clear();
  if (autoContinueDepth == 0)
    rememberManualGoLaunch({ req->cueId });
  // Entrada da cue seguinte (não a «saída» desta).
  armNextEntryAfterFire(req->cueId, regionLoop, req->generation, autoContinueDepth, false);
}

bool CommandDispatcher::fireParallelGroup(const std::vector<juce::String>& childCueIds,
                                          int indexBefore,
                                          const juce::String& groupId,
                                          const juce::String& groupTransition)
{
  if (scheduler == nullptr || engine == nullptr)
    return true;

  if (engine->isPanicked())
  {
    lastError = cuedeck::u8s(u8"Motor em PANIC; rearme necessário.");
    return true;
  }

  if (childCueIds.empty())
  {
    lastError = cuedeck::u8s(u8"O grupo não tem membros.");
    return true;
  }

  const auto generation = scheduler->currentGeneration();

  struct ChildLaunch
  {
    juce::File path;
    juce::String busId;
    juce::String label;
    juce::String cueId;
    double gainDb = 0.0;
    cuedeck::audio::PlayRegion region;
  };

  std::vector<ChildLaunch> launches;
  launches.reserve(childCueIds.size());

  auto findChild = [this](const juce::String& id) -> const cuedeck::persistence::CueDefinition*
  {
    if (store == nullptr || id.isEmpty())
      return nullptr;
    for (const auto& cue : store->getProject().cues)
      if (cue.id == id)
        return &cue;
    return nullptr;
  };

  for (const auto& childId : childCueIds)
  {
    const auto* child = findChild(childId);
    if (child == nullptr)
    {
      lastError = cuedeck::u8s(u8"O grupo não arranca: membro em falta.");
      return true;
    }

    const bool playsFile = child->type.isEmpty() || child->type.equalsIgnoreCase("Audio");
    if (! playsFile)
      continue;

    const auto displayName = child->name.isNotEmpty() ? child->name : child->id;
    if (child->mediaPath.isEmpty())
    {
      lastError = cuedeck::u8s(u8"O grupo não arranca: ") + displayName
                  + cuedeck::u8s(u8" não tem ficheiro.");
      return true;
    }

    auto path = juce::File(child->mediaPath);
    if (! path.existsAsFile())
      path = cuedeck::media::MediaLibrary::resolvePath(child->mediaPath);
    if (! path.existsAsFile())
    {
      lastError = cuedeck::u8s(u8"O grupo não arranca: ficheiro em falta em ") + displayName
                  + " (" + child->mediaPath + ").";
      return true;
    }

    ChildLaunch launch;
    launch.path = path;
    launch.busId = child->busSends.empty() ? "bus.pa" : child->busSends.front().busId;
    launch.label = child->number + cuedeck::u8s(u8" — ") + child->name;
    launch.cueId = child->id;
    launch.gainDb = child->gainDb;
    launch.region.startSec = child->startSec;
    launch.region.endSec = child->endSec;
    launch.region.fadeInSec = child->fadeInSec;
    launch.region.fadeOutSec = child->fadeOutSec > 0.0 ? child->fadeOutSec : child->fadeSec;
    launch.region.loop = child->loop;
    launches.push_back(std::move(launch));
  }

  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return true;

  for (const auto& launch : launches)
  {
    if (engine->isPanicked() || scheduler->currentGeneration() != generation)
      return true;

    juce::String error;
    const auto& label = launch.label.isNotEmpty() ? launch.label : launch.cueId;
    if (! playAudio(launch.path, launch.busId, label, launch.gainDb, launch.cueId, launch.region, error))
    {
      lastError = error.isNotEmpty()
                    ? error
                    : cuedeck::u8s(u8"O grupo não arranca: não foi possível reproduzir ") + label + ".";
      return true;
    }
  }

  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return true;

  // Standby avança para a cue a seguir ao grupo. A ENTRADA dessa cue decide:
  // Follow → armar filhos; Continue → disparar já; GO → esperar.
  (void) groupTransition;
  if (indexBefore + 1 < scheduler->cueCount())
    scheduler->armStandby(indexBefore + 1);

  lastGeneration = generation;
  lastError.clear();
  {
    std::vector<juce::String> ids;
    ids.reserve(launches.size());
    for (const auto& launch : launches)
      ids.push_back(launch.cueId);
    if (! ids.empty())
      rememberManualGoLaunch(ids, groupId.isNotEmpty() ? groupId : ids.front());
  }

  const auto* next = scheduler->standbyCue();
  const auto nextEntry = next != nullptr ? entryModeForCueId(next->id) : juce::String("Manual");
  if (nextEntry == "AutoFollow" && groupId.isNotEmpty() && ! launches.empty())
  {
    for (const auto& launch : launches)
    {
      followArms.erase(std::remove_if(followArms.begin(), followArms.end(),
                                      [&](const FollowArm& arm) { return arm.cueId == launch.cueId; }),
                       followArms.end());
      followArms.push_back({ launch.cueId, generation, groupId });
    }
  }
  else if (nextEntry == "AutoContinue")
  {
    fireStandbyCue(1);
  }
  return true;
}

bool CommandDispatcher::firePlaylist(const std::vector<juce::String>& childCueIds, int indexBefore)
{
  playlistChain.reset();

  if (scheduler == nullptr || engine == nullptr)
    return true;

  if (engine->isPanicked())
  {
    lastError = cuedeck::u8s(u8"Motor em PANIC; rearme necessário.");
    return true;
  }

  if (childCueIds.empty())
  {
    lastError = cuedeck::u8s(u8"A playlist não tem itens.");
    return true;
  }

  const auto generation = scheduler->currentGeneration();
  const auto prefix = cuedeck::u8s(u8"A playlist não arranca: ");
  std::vector<ChildLaunch> audioItems;

  for (const auto& childId : childCueIds)
  {
    const auto* child = findProjectCue(store, childId);
    if (child == nullptr)
    {
      lastError = cuedeck::u8s(u8"A playlist não arranca: membro em falta.");
      return true;
    }

    const bool playsFile = child->type.isEmpty() || child->type.equalsIgnoreCase("Audio");
    if (! playsFile)
      continue;

    ChildLaunch launch;
    if (! prepareAudioChild(*child, launch, lastError, prefix))
      return true;
    audioItems.push_back(std::move(launch));
  }

  if (audioItems.empty())
  {
    lastError = cuedeck::u8s(u8"A playlist não tem itens de áudio.");
    return true;
  }

  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return true;

  juce::String error;
  const auto& first = audioItems.front();
  const auto& label = first.label.isNotEmpty() ? first.label : first.cueId;
  if (! playAudio(first.path, first.busId, label, first.gainDb, first.cueId, first.region, error))
  {
    lastError = error.isNotEmpty() ? error : prefix + label + ".";
    return true;
  }

  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return true;

  PlaylistChain chain;
  chain.currentChildId = first.cueId;
  chain.generation = generation;
  for (size_t i = 1; i < audioItems.size(); ++i)
    chain.pendingChildIds.push_back(audioItems[i].cueId);
  playlistChain = std::move(chain);

  scheduler->armStandby(indexBefore + 1);
  lastGeneration = generation;
  lastError.clear();
  return true;
}

bool CommandDispatcher::continuePlaylist(const juce::String& endedCueId)
{
  if (! playlistChain.has_value() || playlistChain->currentChildId != endedCueId)
    return false;

  if (engine == nullptr || scheduler == nullptr || engine->isPanicked()
      || scheduler->currentGeneration() != playlistChain->generation)
  {
    playlistChain.reset();
    return true;
  }

  if (playlistChain->pendingChildIds.empty())
  {
    playlistChain.reset();
    return true;
  }

  const auto nextId = playlistChain->pendingChildIds.front();
  const auto* child = findProjectCue(store, nextId);
  const auto prefix = cuedeck::u8s(u8"A playlist não arranca: ");
  if (child == nullptr)
  {
    playlistChain.reset();
    lastError = cuedeck::u8s(u8"A playlist não arranca: membro em falta.");
    return true;
  }

  ChildLaunch launch;
  if (! prepareAudioChild(*child, launch, lastError, prefix))
  {
    playlistChain.reset();
    return true;
  }

  juce::String error;
  const auto& label = launch.label.isNotEmpty() ? launch.label : launch.cueId;
  if (! playAudio(launch.path, launch.busId, label, launch.gainDb, launch.cueId, launch.region, error))
  {
    playlistChain.reset();
    lastError = error.isNotEmpty() ? error : prefix + label + ".";
    return true;
  }

  playlistChain->pendingChildIds.erase(playlistChain->pendingChildIds.begin());
  playlistChain->currentChildId = launch.cueId;
  lastError.clear();
  return true;
}

bool CommandDispatcher::fireSequentialGroup(const std::vector<juce::String>& childCueIds, int indexBefore)
{
  groupSequentialChain.reset();

  if (scheduler == nullptr || engine == nullptr)
    return true;

  if (engine->isPanicked())
  {
    lastError = cuedeck::u8s(u8"Motor em PANIC; rearme necessário.");
    return true;
  }

  if (childCueIds.empty())
  {
    lastError = cuedeck::u8s(u8"O grupo não tem membros.");
    return true;
  }

  const auto generation = scheduler->currentGeneration();
  const auto prefix = cuedeck::u8s(u8"O grupo não arranca: ");
  std::vector<ChildLaunch> audioItems;

  for (const auto& childId : childCueIds)
  {
    const auto* child = findProjectCue(store, childId);
    if (child == nullptr)
    {
      lastError = cuedeck::u8s(u8"O grupo não arranca: membro em falta.");
      return true;
    }

    const bool playsFile = child->type.isEmpty() || child->type.equalsIgnoreCase("Audio");
    if (! playsFile)
      continue;

    ChildLaunch launch;
    if (! prepareAudioChild(*child, launch, lastError, prefix))
      return true;
    audioItems.push_back(std::move(launch));
  }

  if (audioItems.empty())
  {
    lastError = cuedeck::u8s(u8"O grupo sequencial não tem áudio.");
    return true;
  }

  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return true;

  juce::String error;
  const auto& first = audioItems.front();
  const auto& label = first.label.isNotEmpty() ? first.label : first.cueId;
  if (! playAudio(first.path, first.busId, label, first.gainDb, first.cueId, first.region, error))
  {
    lastError = error.isNotEmpty() ? error : prefix + label + ".";
    return true;
  }

  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return true;

  GroupSequentialChain chain;
  chain.currentChildId = first.cueId;
  chain.generation = generation;
  for (size_t i = 1; i < audioItems.size(); ++i)
    chain.pendingChildIds.push_back(audioItems[i].cueId);
  groupSequentialChain = std::move(chain);

  scheduler->armStandby(indexBefore + 1);
  lastGeneration = generation;
  lastError.clear();
  return true;
}

bool CommandDispatcher::continueSequentialGroup(const juce::String& endedCueId)
{
  if (! groupSequentialChain.has_value() || groupSequentialChain->currentChildId != endedCueId)
    return false;

  if (engine == nullptr || scheduler == nullptr || engine->isPanicked()
      || scheduler->currentGeneration() != groupSequentialChain->generation)
  {
    groupSequentialChain.reset();
    return true;
  }

  if (groupSequentialChain->pendingChildIds.empty())
  {
    groupSequentialChain.reset();
    return true;
  }

  const auto nextId = groupSequentialChain->pendingChildIds.front();
  const auto* child = findProjectCue(store, nextId);
  const auto prefix = cuedeck::u8s(u8"O grupo sequencial parou: ");
  if (child == nullptr)
  {
    groupSequentialChain.reset();
    lastError = cuedeck::u8s(u8"O grupo sequencial parou: membro em falta.");
    return true;
  }

  ChildLaunch launch;
  if (! prepareAudioChild(*child, launch, lastError, prefix))
  {
    groupSequentialChain.reset();
    return true;
  }

  juce::String error;
  const auto& label = launch.label.isNotEmpty() ? launch.label : launch.cueId;
  if (! playAudio(launch.path, launch.busId, label, launch.gainDb, launch.cueId, launch.region, error))
  {
    groupSequentialChain.reset();
    lastError = error.isNotEmpty() ? error : prefix + label + ".";
    return true;
  }

  groupSequentialChain->pendingChildIds.erase(groupSequentialChain->pendingChildIds.begin());
  groupSequentialChain->currentChildId = launch.cueId;
  lastError.clear();
  return true;
}

void CommandDispatcher::rememberFollow(const juce::String& cueId,
                                       const juce::String& transition,
                                       bool loop,
                                       std::uint64_t generation)
{
  followArms.erase(std::remove_if(followArms.begin(), followArms.end(),
                                  [&](const FollowArm& arm) { return arm.cueId == cueId; }),
                   followArms.end());
  if (transition == "AutoFollow" && ! loop)
    followArms.push_back({ cueId, generation });
}

void CommandDispatcher::rememberEntryDelay(const juce::String& cueId, std::uint64_t generation)
{
  clearEntryDelayArm(cueId);
  if (cueId.isNotEmpty())
    entryDelayArms.push_back({ cueId, generation });
}

void CommandDispatcher::clearEntryDelayArm(const juce::String& cueId)
{
  if (cueId.isEmpty())
    return;
  entryDelayArms.erase(std::remove_if(entryDelayArms.begin(), entryDelayArms.end(),
                                      [&](const EntryDelayArm& arm) { return arm.cueId == cueId; }),
                       entryDelayArms.end());
}

juce::String CommandDispatcher::entryModeForCueId(const juce::String& cueId) const
{
  if (store != nullptr)
  {
    for (const auto& cue : store->getProject().cues)
      if (cue.id == cueId)
        return canonicalTransition(cue.transition);
  }
  if (scheduler != nullptr)
  {
    if (const auto* st = scheduler->standbyCue(); st != nullptr && st->id == cueId)
      return canonicalTransition(st->transition);
    if (const auto* sel = scheduler->selectedCue(); sel != nullptr && sel->id == cueId)
      return canonicalTransition(sel->transition);
  }
  return "Manual";
}

void CommandDispatcher::armNextEntryAfterFire(const juce::String& firedCueId,
                                              bool firedLoop,
                                              std::uint64_t generation,
                                              int autoContinueDepth,
                                              bool firedAlreadyEnded)
{
  if (scheduler == nullptr || engine == nullptr || firedCueId.isEmpty())
    return;
  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return;

  const auto* next = scheduler->standbyCue();
  if (next == nullptr)
    return;

  const auto entry = entryModeForCueId(next->id);
  double entryDelaySec = next->entryDelaySec;
  if (store != nullptr)
  {
    for (const auto& cue : store->getProject().cues)
    {
      if (cue.id == next->id)
      {
        entryDelaySec = cue.entryDelaySec;
        break;
      }
    }
  }

  // Continue, ou TIME com atraso 0: mesma batida do GO.
  // Follow em cue instantânea (já «acabou»): idem.
  if (entry == "AutoContinue"
      || (entry == "Time" && entryDelaySec <= 0.0)
      || (entry == "AutoFollow" && firedAlreadyEnded))
  {
    if (autoContinueDepth < 1)
      fireStandbyCue(autoContinueDepth + 1);
    return;
  }

  // TIME com atraso: wait no motor; ao fim dispara se a standby ainda for esta cue.
  if (entry == "Time" && entryDelaySec > 0.0)
  {
    rememberEntryDelay(next->id, generation);
    engine->armWait(next->id, entryDelaySec);
    return;
  }

  // Follow: a próxima entra quando a cue disparada acabar sozinha.
  if (entry == "AutoFollow" && ! firedLoop)
    rememberFollow(firedCueId, "AutoFollow", false, generation);
}

void CommandDispatcher::onVoiceEndedNaturally(const juce::String& cueId)
{
  if (scheduler == nullptr || engine == nullptr || store == nullptr || cueId.isEmpty())
    return;
  if (engine->isPanicked())
    return;

  // Fim do atraso TIME: dispara a cue se ainda estiver em standby.
  {
    const auto generation = scheduler->currentGeneration();
    bool entryDelayMatched = false;
    entryDelayArms.erase(std::remove_if(entryDelayArms.begin(), entryDelayArms.end(),
                                        [&](const EntryDelayArm& arm)
                                        {
                                          if (arm.cueId != cueId)
                                            return false;
                                          if (arm.generation == generation)
                                            entryDelayMatched = true;
                                          return true;
                                        }),
                         entryDelayArms.end());
    if (entryDelayMatched)
    {
      const auto* st = scheduler->standbyCue();
      if (st != nullptr && st->id == cueId)
        fireStandbyCue();
      return;
    }
  }

  if (continuePlaylist(cueId))
    return;
  if (continueSequentialGroup(cueId))
    return;

  const auto generation = scheduler->currentGeneration();
  bool matched = false;
  juce::String endedGroupId;
  followArms.erase(std::remove_if(followArms.begin(), followArms.end(),
                                  [&](const FollowArm& arm)
                                  {
                                    if (arm.cueId != cueId)
                                      return false;
                                    if (arm.generation == generation)
                                    {
                                      matched = true;
                                      if (arm.groupId.isNotEmpty())
                                        endedGroupId = arm.groupId;
                                    }
                                    return true;
                                  }),
                   followArms.end());
  if (! matched)
    return;

  if (endedGroupId.isNotEmpty())
  {
    fireGroupFollowIfLast(endedGroupId, generation);
    return;
  }

  // Entrada Follow: a standby já aponta para a cue que deve entrar.
  if (scheduler->standbyCue() == nullptr)
    return;
  const auto entry = entryModeForCueId(scheduler->standbyCue()->id);
  if (entry != "AutoFollow")
    return;
  fireStandbyCue();
}

void CommandDispatcher::fireGroupFollowIfLast(const juce::String& groupId, std::uint64_t generation)
{
  if (scheduler == nullptr || engine == nullptr || store == nullptr || groupId.isEmpty())
    return;
  if (engine->isPanicked() || scheduler->currentGeneration() != generation)
    return;

  const bool peersLeft = std::any_of(followArms.begin(), followArms.end(),
                                     [&](const FollowArm& arm)
                                     {
                                       return arm.groupId == groupId && arm.generation == generation;
                                     });
  if (peersLeft)
    return;

  const auto& cues = store->getProject().cues;
  int groupIndex = -1;
  for (int i = 0; i < (int) cues.size(); ++i)
  {
    if (cues[(size_t) i].id == groupId)
    {
      groupIndex = i;
      break;
    }
  }
  if (groupIndex < 0 || groupIndex + 1 >= (int) cues.size())
    return;

  const auto& next = cues[(size_t) (groupIndex + 1)];
  const bool nextIsContainer = next.type.equalsIgnoreCase("Group")
                               || next.type.equalsIgnoreCase("Playlist");
  if (! cueDoesNotPlayFile(next.type) && ! nextIsContainer)
  {
    juce::String mediaPath = next.mediaPath;
    if (mediaPath.isEmpty())
    {
      lastError = cuedeck::u8s(u8"A cue a seguir ao grupo não tem ficheiro.");
      return;
    }
    auto path = juce::File(mediaPath);
    if (! path.existsAsFile())
      path = cuedeck::media::MediaLibrary::resolvePath(mediaPath);
    if (! path.existsAsFile())
    {
      lastError = cuedeck::u8s(u8"Ficheiro em falta a seguir ao grupo: ") + mediaPath;
      return;
    }
  }

  const int previous = scheduler->standbyIndex();
  scheduler->armStandby(groupIndex + 1);
  const auto* armed = scheduler->standbyCue();
  if (armed == nullptr || armed->id != next.id)
  {
    scheduler->armStandby(previous);
    return;
  }

  fireStandbyCue();
}
}

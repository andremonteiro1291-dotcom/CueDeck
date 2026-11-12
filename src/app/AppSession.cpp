#include "app/AppSession.h"
#include "app/Utf8.h"
#include "control/PrimaryClockLossPolicy.h"
#include "media/MediaRelinker.h"

#include <algorithm>

namespace cuedeck::app
{
AppSession::AppSession() = default;
AppSession::~AppSession() { shutdown(); }

void AppSession::clearRecentProjects()
{
  recentStore.clear();
  statusMessage = cuedeck::u8s(u8"Lista de recentes limpa.");
}

void AppSession::initialise()
{
  sessionLock = std::make_unique<SessionLock>();
  if (sessionLock->previousSessionCrashed())
  {
    statusMessage = cuedeck::u8s(
      u8"A sessão anterior não fechou limpo. Projecto parado (sem autoplay). Ver backups .bak se preciso.");
  }
  recentStore.load();
  mediaRoot = juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo");
  demoWav = mediaRoot.getChildFile("sine_440.wav");
  demoProject = juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("cuedeck_demo_project.json");

  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  editDocument = cuedeck::media::EditDocument::makeDemo();
  project.editor = editDocument;
  projectStore.setProject(project);
  projectStore.clearDirty();
  scheduler.setCues(project.cues);
  padBank.setPads(cuedeck::cues::PadBank::makeDemoPads());
  mediaLibrary.scanDemoFolder(mediaRoot);

  audioEngine.prepare(project.sampleRate, project.bufferSize);
  audioEngine.setBuses(project.buses);
  commands.bind(scheduler, audioEngine, projectStore);
  commands.setTimecodeEnabled(false);
  audioEngine.setRouting(project.routing);
  commands.onMidiSendMessage = [this](const juce::MidiMessage& msg)
  {
    if (midiOutput == nullptr)
    {
      statusMessage = cuedeck::u8s(u8"MidiSend: sem saída MIDI aberta.");
      return;
    }
    const double hostSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    midiLoopGuard.rememberOutbound(msg, hostSec);
    midiOutput->sendMessageNow(msg);
    if (msg.isNoteOn())
    {
      const auto off = juce::MidiMessage::noteOff(msg.getChannel(), msg.getNoteNumber());
      midiLoopGuard.rememberOutbound(off, hostSec);
      midiOutput->sendMessageNow(off);
    }
    statusMessage = cuedeck::u8s(u8"MidiSend emitido.");
  };
  commands.onSnapshotRecall = [this](const juce::String& idOrName, juce::String& error) -> bool
  {
    const auto& snaps = projectStore.getProject().snapshots;
    const cuedeck::persistence::SnapshotDefinition* found = nullptr;
    for (const auto& s : snaps)
    {
      if (s.id == idOrName || s.name.equalsIgnoreCase(idOrName))
      {
        found = &s;
        break;
      }
    }
    if (found == nullptr)
    {
      error = cuedeck::u8s(u8"Snapshot «") + idOrName + cuedeck::u8s(u8"» não encontrado.");
      return false;
    }
    for (const auto& g : found->busGains)
    {
      audioEngine.setBusGainDb(g.busId, g.gainDb);
      for (auto& bus : projectStore.getProjectMutable().buses)
        if (bus.id == g.busId)
          bus.gainDb = g.gainDb;
    }
    projectStore.markDirty();
    statusMessage = cuedeck::u8s(u8"Snapshot aplicado (só gains de bus): ") + found->name;
    return true;
  };
  if (project.midiBindings.empty())
  {
    midiRouter.applyDefaultBindings();
    midiRouter.bindArmStandby(40);
  }
  else
  {
    midiRouter.applyBindings(project.midiBindings);
  }
  openMidiInputFromPreference();
  openMidiOutputFromPreference();
  midiClockTx.setEnabled(project.midiClockOutEnabled);
  midiClockTx.setBpm(project.midiClockOutBpm > 0.0 ? project.midiClockOutBpm : 120.0);
  midiClockTx.setSendCallback([this](const juce::MidiMessage& msg)
  {
    if (midiOutput == nullptr)
      return;
    const double hostSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    midiLoopGuard.rememberOutbound(msg, hostSec);
    midiOutput->sendMessageNow(msg);
  });
  tcClock.setRunning(false);
  if (! (sessionLock != nullptr && sessionLock->previousSessionCrashed()))
    statusMessage = "Projecto demo carregado com biblioteca de media.";
}

void AppSession::shutdown()
{
  midiDispatchEnabled.store(false, std::memory_order_release);
  sleepGuard.setShowActive(false);
  closeMidiInput();
  closeMidiOutput();
  audioEngine.shutdown();
  if (sessionLock != nullptr)
  {
    sessionLock->clearCleanly();
    sessionLock.reset();
  }
}

juce::StringArray AppSession::availableMidiInputNames() const
{
  juce::StringArray names;
  for (const auto& d : juce::MidiInput::getAvailableDevices())
    names.add(d.name);
  return names;
}

juce::StringArray AppSession::availableMidiInputIds() const
{
  juce::StringArray ids;
  for (const auto& d : juce::MidiInput::getAvailableDevices())
    ids.add(d.identifier);
  return ids;
}

void AppSession::openMidiInputFromPreference()
{
  juce::String error;
  const auto& project = projectStore.getProject();
  const bool hasPreference = project.midiInputDeviceId.isNotEmpty();
  if (! openMidiInputById(project.midiInputDeviceId, project.midiInputDeviceName,
                          ! hasPreference, error)
      && error.isNotEmpty())
  {
    statusMessage = error;
  }
}

bool AppSession::openMidiInputById(const juce::String& deviceId,
                                   const juce::String& deviceNameHint,
                                   bool allowFirstAvailableFallback,
                                   juce::String& error)
{
  closeMidiInput();
  midiDispatchEnabled.store(false, std::memory_order_release);
  openMidiDeviceId = {};

  const auto devices = juce::MidiInput::getAvailableDevices();
  if (devices.isEmpty())
  {
    error = cuedeck::u8s(u8"MIDI: nenhum dispositivo de entrada.");
    midiStatus = error;
    return false;
  }

  juce::MidiDeviceInfo chosen;
  bool found = false;
  if (deviceId.isNotEmpty())
  {
    for (const auto& d : devices)
    {
      if (d.identifier == deviceId)
      {
        chosen = d;
        found = true;
        break;
      }
    }

    if (! found)
    {
      const auto label = deviceNameHint.isNotEmpty() ? deviceNameHint : deviceId;
      error = cuedeck::u8s(u8"MIDI: o dispositivo preferido «") + label
              + cuedeck::u8s(u8"» não está disponível. Não foi aberto outro.");
      midiStatus = error;
      return false;
    }
  }
  else if (allowFirstAvailableFallback)
  {
    chosen = devices[0];
    found = true;
  }
  else
  {
    error = cuedeck::u8s(u8"MIDI: nenhuma entrada seleccionada.");
    midiStatus = error;
    return false;
  }

  midiInput = juce::MidiInput::openDevice(chosen.identifier, this);
  if (midiInput == nullptr)
  {
    error = cuedeck::u8s(u8"MIDI: não foi possível abrir «") + chosen.name + cuedeck::u8s(u8"».");
    midiStatus = error;
    return false;
  }

  midiInput->start();
  midiDispatchEnabled.store(true, std::memory_order_release);
  openMidiDeviceId = chosen.identifier;
  midiStatus = cuedeck::u8s(u8"MIDI: a ouvir «") + chosen.name + cuedeck::u8s(u8"».");
  error.clear();
  return true;
}

bool AppSession::applyMidiInputDevice(const juce::String& deviceId,
                                      const juce::String& deviceName,
                                      juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram dispositivos MIDI.");
    statusMessage = error;
    return false;
  }

  auto& project = projectStore.getProjectMutable();
  project.midiInputDeviceId = deviceId;
  project.midiInputDeviceName = deviceName;
  projectStore.markDirty();

  if (deviceId.isEmpty())
  {
    closeMidiInput();
    openMidiDeviceId = {};
    midiStatus = cuedeck::u8s(u8"MIDI: nenhuma entrada seleccionada.");
    statusMessage = midiStatus;
    error.clear();
    return true;
  }

  if (! openMidiInputById(deviceId, deviceName, false, error))
  {
    statusMessage = error;
    return false;
  }

  statusMessage = midiStatus;
  return true;
}

void AppSession::closeMidiInput()
{
  midiDispatchEnabled.store(false, std::memory_order_release);
  if (midiInput != nullptr)
  {
    midiInput->stop();
    midiInput.reset();
  }
  openMidiDeviceId = {};
}

juce::StringArray AppSession::availableMidiOutputNames() const
{
  juce::StringArray names;
  for (const auto& d : juce::MidiOutput::getAvailableDevices())
    names.add(d.name);
  return names;
}

juce::StringArray AppSession::availableMidiOutputIds() const
{
  juce::StringArray ids;
  for (const auto& d : juce::MidiOutput::getAvailableDevices())
    ids.add(d.identifier);
  return ids;
}

void AppSession::openMidiOutputFromPreference()
{
  juce::String error;
  const auto& project = projectStore.getProject();
  const bool hasPreference = project.midiOutputDeviceId.isNotEmpty();
  openMidiOutputById(project.midiOutputDeviceId, project.midiOutputDeviceName,
                     ! hasPreference, error);
}

bool AppSession::openMidiOutputById(const juce::String& deviceId,
                                    const juce::String& deviceNameHint,
                                    bool allowFirstAvailableFallback,
                                    juce::String& error)
{
  closeMidiOutput();
  openMidiOutputDeviceId = {};

  const auto devices = juce::MidiOutput::getAvailableDevices();
  if (devices.isEmpty())
  {
    error = cuedeck::u8s(u8"MIDI OUT: nenhum dispositivo (feedback desligado).");
    midiOutputStatus = error;
    return false;
  }

  juce::MidiDeviceInfo chosen;
  bool found = false;
  if (deviceId.isNotEmpty())
  {
    for (const auto& d : devices)
    {
      if (d.identifier == deviceId)
      {
        chosen = d;
        found = true;
        break;
      }
    }
    if (! found)
    {
      const auto label = deviceNameHint.isNotEmpty() ? deviceNameHint : deviceId;
      error = cuedeck::u8s(u8"MIDI OUT: o dispositivo preferido «") + label
              + cuedeck::u8s(u8"» não está disponível. Não foi aberto outro.");
      midiOutputStatus = error;
      return false;
    }
  }
  else if (allowFirstAvailableFallback)
  {
    chosen = devices[0];
    found = true;
  }
  else
  {
    error = cuedeck::u8s(u8"MIDI OUT: nenhuma saída seleccionada.");
    midiOutputStatus = error;
    return false;
  }

  midiOutput = juce::MidiOutput::openDevice(chosen.identifier);
  if (midiOutput == nullptr)
  {
    error = cuedeck::u8s(u8"MIDI OUT: não foi possível abrir «") + chosen.name + cuedeck::u8s(u8"».");
    midiOutputStatus = error;
    return false;
  }

  openMidiOutputDeviceId = chosen.identifier;
  midiOutputStatus = cuedeck::u8s(u8"MIDI OUT: «") + chosen.name
                     + cuedeck::u8s(u8"» (feedback GO; Thru desligado).");
  error.clear();
  return true;
}

bool AppSession::applyMidiOutputDevice(const juce::String& deviceId,
                                       const juce::String& deviceName,
                                       juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram dispositivos MIDI.");
    statusMessage = error;
    return false;
  }

  auto& project = projectStore.getProjectMutable();
  project.midiOutputDeviceId = deviceId;
  project.midiOutputDeviceName = deviceName;
  projectStore.markDirty();

  if (deviceId.isEmpty())
  {
    closeMidiOutput();
    midiOutputStatus = cuedeck::u8s(u8"MIDI OUT: nenhuma saída seleccionada.");
    statusMessage = midiOutputStatus;
    error.clear();
    return true;
  }

  if (! openMidiOutputById(deviceId, deviceName, false, error))
  {
    statusMessage = error;
    return false;
  }

  statusMessage = midiOutputStatus;
  return true;
}

void AppSession::closeMidiOutput()
{
  midiOutput.reset();
  openMidiOutputDeviceId = {};
  midiOutputStatus = cuedeck::u8s(u8"MIDI OUT: fechado.");
}

void AppSession::sendGoFeedback(const juce::MidiMessage& trigger, double hostTimeSec)
{
  if (! midiFeedbackEnabled || midiOutput == nullptr || ! trigger.isNoteOn())
    return;

  const auto on = juce::MidiMessage::noteOn(trigger.getChannel(), trigger.getNoteNumber(),
                                            (juce::uint8) 1);
  const auto off = juce::MidiMessage::noteOff(trigger.getChannel(), trigger.getNoteNumber());
  midiLoopGuard.rememberOutbound(on, hostTimeSec);
  midiLoopGuard.rememberOutbound(off, hostTimeSec);
  midiOutput->sendMessageNow(on);
  midiOutput->sendMessageNow(off);
}

void AppSession::handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage& message)
{
  if (! midiDispatchEnabled.load(std::memory_order_acquire))
    return;
  // O callback MIDI não é a message thread: o despacho do GO fica lá.
  juce::MessageManager::callAsync([this, message]
  {
    if (! midiDispatchEnabled.load(std::memory_order_acquire))
      return;
    handleMidiMessage(message);
  });
}

void AppSession::setMode(SessionMode next) noexcept
{
  // Ao sair de Espetáculo, grava gains/mute/solo vivos dos faders no projecto.
  if (sessionMode == SessionMode::Espetaculo && next != SessionMode::Espetaculo)
  {
    for (auto& bus : projectStore.getProjectMutable().buses)
    {
      bus.gainDb = audioEngine.getBusGainDb(bus.id);
      bus.muted = audioEngine.isBusMuted(bus.id);
      bus.solo = audioEngine.isBusSolo(bus.id);
    }
    projectStore.markDirty();
    statusMessage = cuedeck::u8s(u8"Saída de Espetáculo: estado dos buses gravado no projecto.");
  }
  sessionMode = next;
  // Só Espetáculo impede suspensão; Preparação/Ensaio libertam o SO.
  sleepGuard.setShowActive(next == SessionMode::Espetaculo);
}

void AppSession::tick(double deltaSec)
{
  midiClockTx.advance(deltaSec);
}

void AppSession::setPrimaryClockLossPolicy(const juce::String& policyId)
{
  const auto action = cuedeck::control::parsePrimaryClockLossPolicy(policyId);
  projectStore.getProjectMutable().primaryClockLossPolicy =
    cuedeck::control::primaryClockLossPolicyId(action);
  projectStore.markDirty();
}

juce::String AppSession::primaryClockLossPolicy() const
{
  return projectStore.getProject().primaryClockLossPolicy.isNotEmpty()
           ? projectStore.getProject().primaryClockLossPolicy
           : "ContinueInternal";
}

void AppSession::evaluateExternalClockLock(double hostSec)
{
  constexpr double kLockTimeoutSec = 1.0;
  if (! externalTcLocked || lastExternalTcHostSec < 0.0)
    return;
  if ((hostSec - lastExternalTcHostSec) < kLockTimeoutSec)
    return;

  externalTcLocked = false;
  tcClock.clearLock();
  const auto action = cuedeck::control::parsePrimaryClockLossPolicy(primaryClockLossPolicy());
  const auto decision = cuedeck::control::decidePrimaryClockLoss(action);
  clockLossStatus = decision.statusPt;
  statusMessage = decision.statusPt;
  if (decision.stopAll)
  {
    audioEngine.stopAllImmediate();
    midiClockTx.stop();
  }
}

juce::String AppSession::midiClockStatus() const
{
  juce::String s = midiClockIn.statusText();
  if (midiClockTx.isEnabled())
  {
    s += cuedeck::u8s(u8" · OUT ");
    s += midiClockTx.isRunning() ? cuedeck::u8s(u8"a emitir") : cuedeck::u8s(u8"armado");
    s += cuedeck::u8s(u8" @ ") + juce::String(midiClockTx.bpm(), 1) + " BPM";
    s += cuedeck::u8s(u8" (não sincroniza o PA)");
  }
  else
  {
    s += cuedeck::u8s(u8" · OUT desligado");
  }
  return s;
}

juce::File AppSession::resolveMedia(const juce::String& relativeOrAbsolute) const
{
  return cuedeck::media::MediaLibrary::resolvePath(relativeOrAbsolute);
}

bool AppSession::saveProject(juce::String& error)
{
  return saveProjectToFile(demoProject, error);
}

bool AppSession::saveProjectToFile(const juce::File& file, juce::String& error)
{
  if (file.getFullPathName().isEmpty())
  {
    error = cuedeck::u8s(u8"Caminho de gravação vazio.");
    statusMessage = error;
    return false;
  }
  projectStore.getProjectMutable().editor = editDocument;
  projectStore.getProjectMutable().midiBindings = midiRouter.exportBindings();
  if (! projectStore.saveToFile(file, error))
    return false;
  demoProject = file;
  recentStore.touch(file);
  statusMessage = cuedeck::u8s(u8"Projecto guardado: ") + file.getFileName();
  return true;
}

bool AppSession::loadProject(juce::String& error)
{
  return loadProjectFromFile(demoProject, error);
}

bool AppSession::loadProjectFromFile(const juce::File& file, juce::String& error)
{
  if (! projectStore.loadFromFile(file, error))
    return false;

  demoProject = file;
  applyLoadedProjectState();
  recentStore.touch(file);
  statusMessage = cuedeck::u8s(u8"Projecto reaberto (sem autoplay).");
  return true;
}

bool AppSession::resetToDemoProject(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se carrega o demo.");
    statusMessage = error;
    return false;
  }

  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  editDocument = cuedeck::media::EditDocument::makeDemo();
  project.editor = editDocument;
  projectStore.setProject(project);
  projectStore.markDirty();
  padBank.setPads(cuedeck::cues::PadBank::makeDemoPads());
  demoProject = juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("cuedeck_demo_project.json");
  applyLoadedProjectState();
  statusMessage = cuedeck::u8s(u8"Projecto demo carregado (sem autoplay). Guardar como… para ficheiro permanente.");
  error.clear();
  return true;
}

bool AppSession::resetToBlankProject(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se cria projecto vazio.");
    statusMessage = error;
    return false;
  }

  auto project = cuedeck::persistence::ProjectStore::makeBlankProject();
  editDocument = {};
  project.editor = editDocument;
  projectStore.setProject(project);
  projectStore.markDirty();
  padBank.setPads({});
  demoProject = juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("cuedeck_blank_project.json");
  applyLoadedProjectState();
  statusMessage = cuedeck::u8s(u8"Projecto vazio (só buses). Guardar como… para ficheiro permanente.");
  error.clear();
  return true;
}

bool AppSession::restoreProjectFromBackup(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se restaura backup.");
    statusMessage = error;
    return false;
  }
  if (! projectStore.restoreFromLatestBackup(demoProject, error))
  {
    if (error.isEmpty())
      error = cuedeck::u8s(u8"Nenhum backup .bak1–.bak3 encontrado junto do projecto.");
    statusMessage = error;
    return false;
  }

  applyLoadedProjectState();
  recentStore.touch(demoProject);
  statusMessage = cuedeck::u8s(u8"Projecto recuperado do backup rotativo (sem autoplay).");
  return true;
}

bool AppSession::removeCue(const juce::String& cueId, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se apagam cues.");
    statusMessage = error;
    return false;
  }
  if (! projectStore.removeCue(cueId))
  {
    error = cuedeck::u8s(u8"Cue não encontrada para apagar.");
    statusMessage = error;
    return false;
  }
  scheduler.setCues(projectStore.getProject().cues);
  statusMessage = cuedeck::u8s(u8"Cue apagada.");
  error.clear();
  return true;
}

juce::String AppSession::duplicateCue(const juce::String& cueId, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se duplicam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.duplicateCue(cueId);
  if (id.isEmpty())
  {
    error = cuedeck::u8s(u8"Cue não encontrada para duplicar.");
    statusMessage = error;
    return {};
  }
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Cue duplicada.");
  error.clear();
  return id;
}

juce::String AppSession::insertBlankAudioCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertBlankAudioCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Nova cue Áudio criada (sem ficheiro).");
  error.clear();
  return id;
}

juce::String AppSession::insertWaitCue(juce::String& error, double durationSec)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertWaitCue(scheduler.selectedIndex(), durationSec);
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Wait inserida (") + juce::String(durationSec, 2)
                  + cuedeck::u8s(u8" s).");
  error.clear();
  return id;
}

bool AppSession::moveCue(const juce::String& cueId, int delta, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se reordenam cues.");
    statusMessage = error;
    return false;
  }
  if (! projectStore.moveCue(cueId, delta))
  {
    error = cuedeck::u8s(u8"Não foi possível mover a cue.");
    statusMessage = error;
    return false;
  }
  const auto standbyId = scheduler.standbyCue() != nullptr ? scheduler.standbyCue()->id : juce::String();
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(cueId);
  if (standbyId.isNotEmpty())
    scheduler.armStandbyById(standbyId);
  statusMessage = cuedeck::u8s(u8"Cue reordenada.");
  error.clear();
  return true;
}

juce::String AppSession::insertMarkerCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertMarkerCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Marcador inserido.");
  error.clear();
  return id;
}

bool AppSession::cycleCueTransition(const juce::String& cueId, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se altera a transição.");
    statusMessage = error;
    return false;
  }
  if (! projectStore.cycleCueTransition(cueId))
  {
    error = cuedeck::u8s(u8"Cue não encontrada.");
    statusMessage = error;
    return false;
  }
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(cueId);
  juce::String transition = "Manual";
  for (const auto& c : projectStore.getProject().cues)
    if (c.id == cueId)
      transition = c.transition;
  statusMessage = cuedeck::u8s(u8"Transição: ") + transition;
  error.clear();
  return true;
}

bool AppSession::renumberCuesSequential(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se renumeram cues.");
    statusMessage = error;
    return false;
  }
  const auto selectedId = scheduler.selectedCue() != nullptr ? scheduler.selectedCue()->id : juce::String();
  const auto standbyId = scheduler.standbyCue() != nullptr ? scheduler.standbyCue()->id : juce::String();
  projectStore.renumberCuesSequential();
  scheduler.setCues(projectStore.getProject().cues);
  if (selectedId.isNotEmpty())
    scheduler.selectById(selectedId);
  if (standbyId.isNotEmpty())
    scheduler.armStandbyById(standbyId);
  statusMessage = cuedeck::u8s(u8"Cues renumeradas 01…N pela ordem da lista.");
  error.clear();
  return true;
}

juce::String AppSession::insertGroupCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertGroupCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Grupo Parallel vazio criado (adicionar filhos no inspector).");
  error.clear();
  return id;
}

juce::String AppSession::insertPlaylistCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertPlaylistCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Playlist vazia criada (adicionar itens no inspector).");
  error.clear();
  return id;
}

juce::String AppSession::insertSnapshotCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertSnapshotCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = projectStore.getProject().snapshots.empty()
                    ? cuedeck::u8s(u8"Cue Snapshot criada (sem snapshot no projecto — capture primeiro).")
                    : cuedeck::u8s(u8"Cue Snapshot criada (liga ao último snapshot).");
  error.clear();
  return id;
}

juce::String AppSession::insertFadeCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertFadeCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Cue Fade PA criada (−6 dB / 1 s).");
  error.clear();
  return id;
}

juce::String AppSession::insertMidiSendCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertMidiSendCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Cue MidiSend criada (note/36/1/100).");
  error.clear();
  return id;
}

juce::String AppSession::insertTimecodeCue(juce::String& error)
{
  error = cuedeck::u8s(u8"LTC / MTC desativados a pedido do operador.");
  return {};
}

juce::String AppSession::insertStopCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertStopCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Cue Stop All criada (para todas as vozes; fade 0,25 s).");
  error.clear();
  return id;
}

juce::String AppSession::insertPauseCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertPauseCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Cue Pause All criada (pausa todas as vozes).");
  error.clear();
  return id;
}

juce::String AppSession::insertResumeCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertResumeCue(scheduler.selectedIndex());
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Cue Resume All criada (retoma vozes em pausa).");
  error.clear();
  return id;
}

bool AppSession::cycleGroupMode(const juce::String& cueId, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se editam grupos.");
    statusMessage = error;
    return false;
  }
  if (! projectStore.cycleGroupMode(cueId))
  {
    error = cuedeck::u8s(u8"Seleccione um Group para alternar Parallel/Sequential.");
    statusMessage = error;
    return false;
  }
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(cueId);
  juce::String mode = "Parallel";
  for (const auto& c : projectStore.getProject().cues)
    if (c.id == cueId)
      mode = c.groupMode;
  statusMessage = cuedeck::u8s(u8"Modo do grupo: ") + mode
                  + cuedeck::u8s(u8" (Stems continua recusado no GO).");
  error.clear();
  return true;
}

bool AppSession::appendCueChild(const juce::String& parentId, const juce::String& childId, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se editam grupos.");
    statusMessage = error;
    return false;
  }
  if (parentId.isEmpty() || childId.isEmpty() || parentId == childId)
  {
    error = cuedeck::u8s(u8"Pai/filho inválidos para o grupo.");
    statusMessage = error;
    return false;
  }

  std::vector<juce::String> children;
  bool foundParent = false;
  for (const auto& c : projectStore.getProject().cues)
  {
    if (c.id != parentId)
      continue;
    if (! c.type.equalsIgnoreCase("Group") && ! c.type.equalsIgnoreCase("Playlist"))
    {
      error = cuedeck::u8s(u8"A cue seleccionada não é Group nem Playlist.");
      statusMessage = error;
      return false;
    }
    children = c.childCueIds;
    foundParent = true;
    break;
  }
  if (! foundParent)
  {
    error = cuedeck::u8s(u8"Group/Playlist não encontrado.");
    statusMessage = error;
    return false;
  }
  for (const auto& id : children)
  {
    if (id == childId)
    {
      error = cuedeck::u8s(u8"O candidato já é filho deste grupo.");
      statusMessage = error;
      return false;
    }
  }
  children.push_back(childId);
  if (! projectStore.updateCueChildren(parentId, children))
  {
    error = cuedeck::u8s(u8"Falha ao actualizar filhos.");
    statusMessage = error;
    return false;
  }
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(parentId);
  statusMessage = cuedeck::u8s(u8"Filho acrescentado ao grupo/lista.");
  error.clear();
  return true;
}

bool AppSession::removeCueChild(const juce::String& parentId,
                                const juce::String& childId,
                                juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram grupos.");
    statusMessage = error;
    return false;
  }
  if (parentId.isEmpty() || childId.isEmpty())
  {
    error = cuedeck::u8s(u8"Pai/filho inválidos para remoção do grupo.");
    statusMessage = error;
    return false;
  }

  std::vector<juce::String> children;
  bool foundParent = false;
  for (const auto& c : projectStore.getProject().cues)
  {
    if (c.id != parentId)
      continue;
    if (! c.type.equalsIgnoreCase("Group") && ! c.type.equalsIgnoreCase("Playlist"))
    {
      error = cuedeck::u8s(u8"A cue seleccionada não é Group nem Playlist.");
      statusMessage = error;
      return false;
    }
    children = c.childCueIds;
    foundParent = true;
    break;
  }
  if (! foundParent)
  {
    error = cuedeck::u8s(u8"Group/Playlist não encontrado.");
    statusMessage = error;
    return false;
  }

  const auto before = children.size();
  children.erase(std::remove(children.begin(), children.end(), childId), children.end());
  if (children.size() == before)
  {
    error = cuedeck::u8s(u8"O candidato não é filho deste grupo.");
    statusMessage = error;
    return false;
  }
  if (! projectStore.updateCueChildren(parentId, children))
  {
    error = cuedeck::u8s(u8"Falha ao actualizar filhos.");
    statusMessage = error;
    return false;
  }
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(parentId);
  statusMessage = cuedeck::u8s(u8"Filho removido do grupo/lista (cue mantida).");
  error.clear();
  return true;
}

juce::String AppSession::captureBusGainsSnapshot(const juce::String& name)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    statusMessage = cuedeck::u8s(u8"Em Espetáculo não se capturam snapshots.");
    return {};
  }
  // Sincroniza gains do motor (faders vivos) para o documento antes de capturar.
  for (auto& bus : projectStore.getProjectMutable().buses)
    bus.gainDb = audioEngine.getBusGainDb(bus.id);
  const auto id = projectStore.captureBusGainsSnapshot({}, name);
  if (id.isEmpty())
  {
    statusMessage = cuedeck::u8s(u8"Captura de snapshot falhou (nome vazio).");
    return {};
  }
  // Se a cue seleccionada é Snapshot sem alvo, liga ao recém-capturado.
  if (const auto* sel = scheduler.selectedCue())
  {
    const auto type = sel->type.trim();
    if ((type.equalsIgnoreCase("Snapshot") || type.equalsIgnoreCase("Recall")
         || type.equalsIgnoreCase("SnapshotRecall"))
        && sel->mediaPath.isEmpty())
    {
      projectStore.updateCueMediaPath(sel->id, id);
      scheduler.setCues(projectStore.getProject().cues);
      scheduler.selectById(sel->id);
    }
  }
  statusMessage = cuedeck::u8s(u8"Snapshot capturado (só gains de bus): ") + name
                  + " [" + id + "]";
  return id;
}

bool AppSession::removeLastSnapshot(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se removem snapshots.");
    statusMessage = error;
    return false;
  }
  const auto& snaps = projectStore.getProject().snapshots;
  if (snaps.empty())
  {
    error = cuedeck::u8s(u8"Não há snapshots para remover.");
    statusMessage = error;
    return false;
  }
  const auto id = snaps.back().id;
  const auto name = snaps.back().name;
  if (! projectStore.removeSnapshot(id))
  {
    error = cuedeck::u8s(u8"Falha ao remover snapshot.");
    statusMessage = error;
    return false;
  }
  scheduler.setCues(projectStore.getProject().cues);
  statusMessage = cuedeck::u8s(u8"Snapshot removido: ") + name + " [" + id + "]";
  error.clear();
  return true;
}

bool AppSession::pruneOrphanChildren(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se limpam grupos.");
    statusMessage = error;
    return false;
  }
  const int n = projectStore.pruneOrphanChildren();
  scheduler.setCues(projectStore.getProject().cues);
  statusMessage = n == 0
                    ? cuedeck::u8s(u8"Sem filhos órfãos para limpar.")
                    : (cuedeck::u8s(u8"Removidas ") + juce::String(n)
                       + cuedeck::u8s(u8" referência(s) órfã(s) em Group/Playlist."));
  error.clear();
  return true;
}

bool AppSession::relinkMissingMedia(juce::String& error, const juce::File& extraSearchRoot)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se religam ficheiros de media.");
    statusMessage = error;
    return false;
  }

  std::vector<juce::File> roots;
  if (extraSearchRoot.isDirectory())
    roots.push_back(extraSearchRoot);
  roots.push_back(mediaRoot);
  roots.push_back(mediaRoot.getChildFile("imported"));
  const auto result = cuedeck::media::relinkMissingAudioByFileName(
    projectStore.getProjectMutable(), roots);
  if (result.relinked > 0)
  {
    projectStore.markDirty();
    scheduler.setCues(projectStore.getProject().cues);
  }

  statusMessage = cuedeck::u8s(u8"Religar: ")
                  + juce::String(result.relinked) + cuedeck::u8s(u8" ok, ")
                  + juce::String(result.stillMissing) + cuedeck::u8s(u8" em falta.");
  if (extraSearchRoot.isDirectory())
    statusMessage += cuedeck::u8s(u8" Pasta: ") + extraSearchRoot.getFullPathName();
  if (result.relinked == 0 && result.stillMissing > 0)
  {
    error = statusMessage;
    return false;
  }
  error.clear();
  return true;
}

bool AppSession::exportDiagnostic(juce::File& outFile, juce::String& error)
{
  cuedeck::diagnostics::DiagnosticSnapshot snap;
  snap.osName = juce::SystemStats::getOperatingSystemName();
  {
    const auto& project = projectStore.getProject();
    snap.projectName = project.name;
    snap.cueCount = (int) project.cues.size();
    snap.snapshotCount = (int) project.snapshots.size();
    for (const auto& snapItem : project.snapshots)
      snap.snapshotNames.add(snapItem.name.isNotEmpty() ? snapItem.name : snapItem.id);
  }
  switch (sessionMode)
  {
    case SessionMode::Espetaculo: snap.sessionMode = cuedeck::u8s(u8"Espetáculo"); break;
    case SessionMode::Ensaio: snap.sessionMode = "Ensaio"; break;
    default: snap.sessionMode = cuedeck::u8s(u8"Preparação"); break;
  }
  snap.projectPath = demoProject.getFullPathName();
  snap.deviceStatus = audioEngine.deviceStatus();
  snap.secondaryStatus = audioEngine.secondaryStatus();
  snap.secondaryOverflowFrames = (juce::int64) audioEngine.secondaryOverflowFrames();
  snap.secondaryUnderflowBlocks = (juce::int64) audioEngine.secondaryUnderflowBlocks();
  snap.midiInputStatus = midiStatus;
  snap.midiOutputStatus = midiOutputStatus;
  snap.midiClockStatus = midiClockStatus();
  snap.mtcStatus = mtcStatus();
  snap.mscStatus = mscDecoder.statusText() + " | " + mmcDecoder.statusText();
  snap.clockLossStatus = clockLossStatus;
  {
    const auto probe = pluginHost.probe();
    juce::String stateLabel = "NotConfigured";
    if (probe.state == cuedeck::plugins::Vst3HostState::HostReady)
      stateLabel = "HostReady";
    else if (probe.state == cuedeck::plugins::Vst3HostState::SdkPresent)
      stateLabel = "SdkPresent";
    snap.vstProbeStatus = stateLabel + " — " + juce::String(probe.detail)
                          + (probe.outOfProcessHosting
                               ? cuedeck::u8s(u8" · OOP")
                               : cuedeck::u8s(u8" · em processo (sem OOP)"));
  }
  snap.timecodeFps = tcClock.frameRate();
  snap.timecodeLocked = tcClock.isLocked();
  snap.sampleRate = audioEngine.sampleRate();
  snap.bufferSize = audioEngine.bufferSize();
  snap.maxVoices = cuedeck::audio::AudioEngine::kMaxVoices;
  snap.activeVoices = audioEngine.activeVoiceCount();
  snap.primaryOpen = audioEngine.isPrimaryDeviceOpen();
  snap.projectDirty = projectStore.isDirty();
  snap.panicked = audioEngine.isPanicked();

  const auto preflight = runPreflight();
  for (const auto& item : preflight.items)
  {
    juce::String line = item.code + ": " + item.message;
    snap.preflightLines.add(line);
  }

  persistMidiBindings();
  for (const auto& b : midiRouter.exportBindings())
  {
    snap.midiMapLines.add(b.kind + " #" + juce::String(b.number)
                          + " ch" + juce::String(b.channel)
                          + (b.command.isNotEmpty() ? (" → " + b.command) : juce::String(" → armStandby")));
  }

  const auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                     .getChildFile("CueDeck");
  dir.createDirectory();
  outFile = dir.getChildFile("diagnostico-"
                             + juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S")
                             + ".md");
  if (! cuedeck::diagnostics::writeDiagnosticReport(outFile, snap, error))
    return false;
  statusMessage = cuedeck::u8s(u8"Diagnóstico escrito em ") + outFile.getFullPathName();
  return true;
}

bool AppSession::exportCueSheet(juce::File& outFile, juce::String& error)
{
  const auto& project = projectStore.getProject();
  juce::String text;
  text << cuedeck::u8s(u8"# Folha de cues — ") << project.name << "\n";
  text << cuedeck::u8s(u8"# Gerado pelo CueDeck (TSV). Não é o projecto .json.\n");
  text << cuedeck::u8s(u8"Nº\tTipo\tNome\tCor\tNotas\tTransição\tDuração_s\tMedia\n");
  for (const auto& cue : project.cues)
  {
    auto cell = [](juce::String s)
    {
      return s.replaceCharacter('\t', ' ').replaceCharacter('\n', ' ').replaceCharacter('\r', ' ');
    };
    text << cell(cue.number) << "\t"
         << cell(cue.type) << "\t"
         << cell(cue.name) << "\t"
         << cell(cue.colourHex) << "\t"
         << cell(cue.notes) << "\t"
         << cell(cue.transition.isNotEmpty() ? cue.transition : "Manual") << "\t"
         << juce::String(cue.durationSec, 3) << "\t"
         << cell(cue.mediaPath) << "\n";
  }

  const auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                     .getChildFile("CueDeck");
  if (! dir.createDirectory() && ! dir.isDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar Documentos/CueDeck.");
    statusMessage = error;
    return false;
  }
  outFile = dir.getChildFile("folha-cues-"
                             + juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S")
                             + ".tsv");
  if (! outFile.replaceWithText(text))
  {
    error = cuedeck::u8s(u8"Falha ao escrever a folha de cues.");
    statusMessage = error;
    return false;
  }
  juce::SystemClipboard::copyTextToClipboard(text);
  statusMessage = cuedeck::u8s(u8"Folha de cues em ") + outFile.getFullPathName()
                  + cuedeck::u8s(u8" (também na área de transferência).");
  return true;
}

bool AppSession::exportMidiMap(juce::File& outFile, juce::String& error)
{
  persistMidiBindings();
  auto bindings = midiRouter.exportBindings();
  std::sort(bindings.begin(), bindings.end(),
            [](const cuedeck::persistence::MidiBinding& a,
               const cuedeck::persistence::MidiBinding& b)
            {
              if (a.kind != b.kind)
                return a.kind < b.kind;
              if (a.number != b.number)
                return a.number < b.number;
              return a.channel < b.channel;
            });

  const auto& project = projectStore.getProject();
  juce::String text;
  text << cuedeck::u8s(u8"# Mapa MIDI — ") << project.name << "\n";
  text << cuedeck::u8s(u8"# IN: ")
       << (project.midiInputDeviceName.isNotEmpty()
             ? project.midiInputDeviceName
             : cuedeck::u8s(u8"(nenhuma preferida)"))
       << cuedeck::u8s(u8" · OUT: ")
       << (project.midiOutputDeviceName.isNotEmpty()
             ? project.midiOutputDeviceName
             : cuedeck::u8s(u8"(nenhuma preferida)"))
       << "\n";
  text << cuedeck::u8s(u8"# kind=note|cc|armStandby. channel 0 = qualquer.\n");
  text << cuedeck::u8s(u8"Kind\tNumber\tChannel\tCommand\n");
  for (const auto& b : bindings)
  {
    text << b.kind << "\t"
         << juce::String(b.number) << "\t"
         << juce::String(b.channel) << "\t"
         << (b.command.isNotEmpty() ? b.command : "(armStandby)") << "\n";
  }

  const auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                     .getChildFile("CueDeck");
  if (! dir.createDirectory() && ! dir.isDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar Documentos/CueDeck.");
    statusMessage = error;
    return false;
  }
  outFile = dir.getChildFile("mapa-midi-"
                             + juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S")
                             + ".tsv");
  if (! outFile.replaceWithText(text))
  {
    error = cuedeck::u8s(u8"Falha ao escrever o mapa MIDI.");
    statusMessage = error;
    return false;
  }
  juce::SystemClipboard::copyTextToClipboard(text);
  statusMessage = cuedeck::u8s(u8"Mapa MIDI em ") + outFile.getFullPathName()
                  + cuedeck::u8s(u8" (também na área de transferência).");
  return true;
}

void AppSession::applyLoadedProjectState()
{
  const bool wasDirty = projectStore.isDirty();
  audioEngine.stopAllImmediate();
  scheduler.setCues(projectStore.getProject().cues);
  audioEngine.setBuses(projectStore.getProject().buses);
  audioEngine.setRouting(projectStore.getProject().routing);
  editDocument = projectStore.getProject().editor;
  midiRouter.applyBindings(projectStore.getProject().midiBindings);
  openMidiInputFromPreference();
  openMidiOutputFromPreference();
  {
    const auto& p = projectStore.getProject();
    midiClockTx.setEnabled(p.midiClockOutEnabled);
    midiClockTx.setBpm(p.midiClockOutBpm > 0.0 ? p.midiClockOutBpm : 120.0);
    midiClockTx.stop();
  }
  lastExternalTcHostSec = -1.0;
  externalTcLocked = false;
  clockLossStatus.clear();
  audioEngine.closeSecondaryOutput();
  juce::String primaryName;
  for (const auto& route : projectStore.getProject().routing)
    if (route.deviceEndpointId == "dev.primary") { primaryName = route.deviceLabel; break; }
  juce::String deviceError;
  if (primaryName.isNotEmpty())
    applyAudioSettings(projectStore.getProject().sampleRate, projectStore.getProject().bufferSize, primaryName, deviceError);
  else
    for (const auto& route : projectStore.getProject().routing)
      if (route.deviceEndpointId == "dev.secondary")
      {
        audioEngine.openSecondaryOutput(route.deviceLabel, projectStore.getProject().sampleRate,
                                         projectStore.getProject().bufferSize, deviceError);
        break;
      }
  tcClock.clearLock();
  if (! wasDirty) projectStore.clearDirty();
}

bool AppSession::playMediaRelative(const juce::String& relativePath,
                                   const juce::String& busId,
                                   const juce::String& voiceLabel,
                                   juce::String& error,
                                   double gainDb, const juce::String& voiceId)
{
  if (audioEngine.isPanicked())
  {
    error = cuedeck::u8s(u8"Motor em PANIC; rearme necessário.");
    statusMessage = error;
    return false;
  }

  auto path = resolveMedia(relativePath);
  if (! path.existsAsFile())
  {
    error = "Media em falta: " + relativePath;
    statusMessage = error;
    return false;
  }

  const bool ok = audioEngine.playFile(path, busId, voiceLabel, gainDb, voiceId, error);
  if (! ok)
    statusMessage = error;
  return ok;
}

bool AppSession::chooseAndImport(juce::String& relativeOut, juce::String& error)
{
  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Importar áudio"),
    juce::File(),
    "*.wav;*.aiff;*.aif;*.flac;*.mp3;*.ogg");

  if (! chooser->browseForFileToOpen())
  {
    error = cuedeck::u8s(u8"Importação cancelada.");
    return false;
  }

  const auto src = chooser->getResult();
  const auto destDir = mediaRoot.getChildFile("imported");
  if (! cuedeck::media::MediaImporter::importFile(src, destDir, relativeOut, error))
  {
    statusMessage = error;
    return false;
  }

  const auto absolute = cuedeck::media::MediaLibrary::resolvePath(relativeOut);
  double duration = 0.0;
  if (! cuedeck::media::MediaLibrary::probeReadable(absolute, duration, error))
  {
    statusMessage = error;
    return false;
  }

  relativeOut = absolute.getFullPathName();
  mediaLibrary.scanDemoFolder(mediaRoot);
  statusMessage = "Ficheiro pronto: " + absolute.getFileName();
  juce::ignoreUnused(duration);
  return true;
}

bool AppSession::assignFileToSelectedCue(const juce::File& source, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se substituem ficheiros.");
    statusMessage = error;
    return false;
  }

  auto* cue = scheduler.selectedCue();
  if (cue == nullptr)
  {
    error = "Nenhuma cue seleccionada.";
    statusMessage = error;
    return false;
  }

  const auto cueId = cue->id;
  juce::String storedPath;
  const auto destDir = mediaRoot.getChildFile("imported");
  if (source.isAChildOf(mediaRoot))
    storedPath = source.getFullPathName();
  else if (! cuedeck::media::MediaImporter::importFile(source, destDir, storedPath, error))
  {
    statusMessage = error;
    return false;
  }

  const auto absolute = cuedeck::media::MediaLibrary::resolvePath(storedPath);
  double duration = 0.0;
  if (! cuedeck::media::MediaLibrary::probeReadable(absolute, duration, error))
  {
    statusMessage = error;
    return false;
  }

  for (auto& c : projectStore.getProjectMutable().cues)
  {
    if (c.id != cueId)
      continue;
    c.mediaPath = absolute.getFullPathName();
    if (duration > 0.0)
      c.durationSec = duration;
    projectStore.markDirty();
    scheduler.setCues(projectStore.getProject().cues);
    scheduler.selectById(c.id);
    statusMessage = "Cue " + c.number + cuedeck::u8s(u8" → ") + absolute.getFileName();
    return true;
  }

  error = cuedeck::u8s(u8"Cue não encontrada no projecto.");
  statusMessage = error;
  return false;
}

bool AppSession::importLibraryFiles(const juce::StringArray& paths, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A importação está bloqueada em Espetáculo.");
    return false;
  }
  int imported = 0;
  juce::StringArray failures;
  for (const auto& path : paths)
  {
    const juce::File source(path);
    juce::String stored, reason;
    double duration = 0.0;
    if (! cuedeck::media::MediaLibrary::probeReadable(source, duration, reason)
        || ! cuedeck::media::MediaImporter::importFile(source, mediaRoot.getChildFile("imported"), stored, reason))
      failures.add(source.getFileName() + ": " + reason);
    else
      ++imported;
  }
  mediaLibrary.scanDemoFolder(mediaRoot);
  error = failures.joinIntoString("\n");
  statusMessage = juce::String(imported) + cuedeck::u8s(u8" ficheiro(s) importado(s) para a biblioteca.");
  return imported > 0;
}

bool AppSession::configureOutput(const juce::String& busId, const juce::String& name,
                                  const juce::String& endpoint, const juce::String& device,
                                  int leftChannel, int rightChannel, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo || name.trim().isEmpty())
  {
    error = cuedeck::u8s(u8"Defina um nome em modo Preparação ou Ensaio.");
    return false;
  }
  auto& project = projectStore.getProjectMutable();
  auto bus = std::find_if(project.buses.begin(), project.buses.end(), [&](const auto& item) { return item.id == busId; });
  if (bus == project.buses.end()) return false;
  if (endpoint != "dev.primary" && endpoint != "dev.secondary" && endpoint != "") return false;
  if (endpoint.isNotEmpty())
  {
    auto* primary = audioEngine.getDeviceManager().getCurrentAudioDevice();
    const int channels = endpoint == "dev.secondary" ? 2 : (primary != nullptr ? primary->getOutputChannelNames().size() : 0);
    if (leftChannel < 0 || rightChannel < 0 || leftChannel >= channels || rightChannel >= channels)
    {
      error = cuedeck::u8s(u8"Canais indisponíveis. Escolha canais ativos do dispositivo.");
      return false;
    }
    if (endpoint == "dev.primary")
    {
      auto& manager = audioEngine.getDeviceManager();
      const auto previousSetup = manager.getAudioDeviceSetup();
      auto setup = previousSetup;
      const int lastChannel = juce::jmax(leftChannel, rightChannel, setup.outputChannels.getHighestBit());
      setup.outputChannels.setRange(0, lastChannel + 1, true);
      setup.useDefaultOutputChannels = false;
      if (setup.outputChannels != previousSetup.outputChannels)
      {
        error = manager.setAudioDeviceSetup(setup, true);
        if (error.isNotEmpty())
        {
          manager.setAudioDeviceSetup(previousSetup, true);
          return false;
        }
      }
    }
    if (endpoint == "dev.secondary")
    {
      for (const auto& route : project.routing)
        if (route.busId != busId && route.deviceEndpointId == endpoint && route.deviceLabel != device)
        {
          error = cuedeck::u8s(u8"A saída secundária já usa outro dispositivo. Configure o mesmo dispositivo em todos os envios secundários.");
          return false;
        }
      if (primary != nullptr && primary->getName() == device)
      {
        error = cuedeck::u8s(u8"Este dispositivo já é a saída principal. Escolha Saída principal para partilhar os canais.");
        return false;
      }
      if (! audioEngine.hasSecondaryOpen() || ! audioEngine.secondaryStatus().startsWith(device + " @ "))
      {
        const auto previousDevice = audioEngine.hasSecondaryOpen()
                                      ? audioEngine.secondaryStatus().upToFirstOccurrenceOf(" @ ", false, false) : juce::String();
        if (! audioEngine.openSecondaryOutput(device, project.sampleRate, project.bufferSize, error))
        {
          juce::String restoreError;
          if (previousDevice.isNotEmpty()) audioEngine.openSecondaryOutput(previousDevice, project.sampleRate, project.bufferSize, restoreError);
          return false;
        }
      }
    }
  }
  auto* primary = audioEngine.getDeviceManager().getCurrentAudioDevice();
  const auto deviceLabel = endpoint == "dev.secondary" ? device : (endpoint == "dev.primary" && primary != nullptr ? primary->getName() : juce::String("Sem dispositivo"));
  bus->name = name.trim();
  bus->deviceLabel = deviceLabel;
  auto route = std::find_if(project.routing.begin(), project.routing.end(), [&](const auto& item) { return item.busId == busId; });
  const cuedeck::persistence::RoutingEntry entry { busId, endpoint, deviceLabel, endpoint.isEmpty() ? std::vector<int>{} : std::vector<int>{leftChannel, rightChannel} };
  if (route == project.routing.end()) project.routing.push_back(entry); else *route = entry;
  projectStore.markDirty();
  audioEngine.setBuses(project.buses);
  audioEngine.setRouting(project.routing);
  return true;
}

bool AppSession::importAudioForSelectedCue(juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se substituem ficheiros.");
    statusMessage = error;
    return false;
  }

  auto chooser = std::make_shared<juce::FileChooser>(
    "Ficheiro da cue",
    juce::File(),
    "*.wav;*.aiff;*.aif;*.flac;*.mp3;*.ogg");

  if (! chooser->browseForFileToOpen())
  {
    error = cuedeck::u8s(u8"Importação cancelada.");
    statusMessage = error;
    return false;
  }

  return assignFileToSelectedCue(chooser->getResult(), error);
}

bool AppSession::importAudioForPad(int padNumber, juce::String& error)
{
  juce::String relative;
  if (! chooseAndImport(relative, error))
    return false;

  auto pads = padBank.getPads();
  bool found = false;
  for (auto& p : pads)
  {
    if (p.number == padNumber)
    {
      p.mediaPath = relative;
      for (const auto& entry : mediaLibrary.getEntries())
      {
        if (entry.relativePath == relative && entry.durationSec > 0.0)
        {
          p.durationSec = entry.durationSec;
          break;
        }
      }
      found = true;
      statusMessage = "Pad " + juce::String(p.number) + cuedeck::u8s(u8" → ") + juce::File(relative).getFileName();
      break;
    }
  }
  if (! found)
  {
    error = cuedeck::u8s(u8"Pad inválido.");
    return false;
  }
  padBank.setPads(std::move(pads));
  return true;
}

bool AppSession::applyAudioSettings(int sampleRate, int bufferSize,
                                    const juce::String& deviceName, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram dispositivos nem o buffer.");
    statusMessage = error;
    return false;
  }

  if (! audioEngine.applyDeviceSetup(sampleRate, bufferSize, deviceName, error))
  {
    statusMessage = error;
    return false;
  }

  projectStore.getProjectMutable().sampleRate = sampleRate;
  projectStore.getProjectMutable().bufferSize = bufferSize;
  projectStore.markDirty();
  audioEngine.setBuses(projectStore.getProject().buses);
  audioEngine.setRouting(projectStore.getProject().routing);

  juce::String secondaryName;
  auto* primary = audioEngine.getDeviceManager().getCurrentAudioDevice();
  for (auto& route : projectStore.getProjectMutable().routing)
  {
    if (route.deviceEndpointId == "dev.primary" && primary != nullptr) route.deviceLabel = primary->getName();
    if (route.deviceEndpointId == "dev.secondary") secondaryName = route.deviceLabel;
  }
  if (secondaryName.isNotEmpty())
  {
    juce::String secondaryError;
    if (! audioEngine.openSecondaryOutput(secondaryName, sampleRate, bufferSize, secondaryError))
      statusMessage = secondaryError;
    else
      statusMessage = cuedeck::u8s(u8"Dispositivos de áudio atualizados.");
    audioEngine.setRouting(projectStore.getProject().routing);
    return true;
  }

  audioEngine.closeSecondaryOutput();
  statusMessage = cuedeck::u8s(u8"Áudio aplicado: ") + juce::String(sampleRate) + " Hz, buffer "
                  + juce::String(bufferSize);
  return true;
}

PreflightResult AppSession::runPreflight()
{
  PreflightService service;
  PreflightResult result;
  result.items = service.evaluate(projectStore.getProject(), audioEngine, midiStatus,
                                  midiOutput != nullptr);

  int blocks = 0;
  int warns = 0;
  for (const auto& item : result.items)
  {
    if (item.severity == PreflightSeverity::Block)
      ++blocks;
    else
      ++warns;
  }

  if (result.items.empty())
    result.status = cuedeck::u8s(u8"Preflight sem bloqueios nem avisos.");
  else
    result.status = cuedeck::u8s(u8"Preflight: ") + juce::String(blocks)
                    + cuedeck::u8s(u8" bloqueios, ") + juce::String(warns)
                    + cuedeck::u8s(u8" avisos.");

  statusMessage = result.status;
  return result;
}

bool AppSession::startMasterRecording(juce::String& error)
{
  const auto directory = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                           .getChildFile("CueDeck")
                           .getChildFile("Recordings");
  if (! audioEngine.startMasterRecording(directory, {}, 24, error))
  {
    statusMessage = error;
    return false;
  }
  statusMessage = audioEngine.masterRecordingStatus();
  return true;
}

void AppSession::stopMasterRecording()
{
  audioEngine.stopMasterRecording();
  statusMessage = audioEngine.masterRecordingStatus();
}

void AppSession::cancelMasterRecording()
{
  audioEngine.cancelMasterRecording();
  statusMessage = audioEngine.masterRecordingStatus();
}

bool AppSession::isMasterRecording() const noexcept
{
  return audioEngine.isMasterRecording();
}

juce::String AppSession::masterRecordingStatus() const
{
  return audioEngine.masterRecordingStatus();
}

void AppSession::persistMidiBindings()
{
  projectStore.getProjectMutable().midiBindings = midiRouter.exportBindings();
  projectStore.markDirty();
  statusMessage = cuedeck::u8s(u8"Ligações MIDI actualizadas no projecto.");
}

void AppSession::handleMidiMessage(const juce::MidiMessage& message)
{
  const double hostSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
  if (midiLoopGuard.isLikelyEcho(message, hostSec))
    return; // Feedback que voltou pela mesma porta — não dispara.

  if (midiClockIn.handleMessage(message, hostSec))
    return; // Clock/transporte MIDI não dispara comandos de espectáculo.

  if (message.isQuarterFrame() || message.isFullFrame())
    return;

  if (auto msc = mscDecoder.handleMessage(message))
  {
    switch (msc->command)
    {
      case cuedeck::control::MscCommand::Go:
        if (msc->unsupportedCueList || msc->unsupportedCuePath)
        {
          statusMessage = mscDecoder.statusText();
          return;
        }
        if (msc->cueNumber.isNotEmpty() && ! scheduler.armStandbyByNumber(msc->cueNumber))
        {
          statusMessage = cuedeck::u8s(u8"MSC GO: cue «") + msc->cueNumber
                          + cuedeck::u8s(u8"» não encontrada.");
          return;
        }
        commands.dispatch(cuedeck::control::Command::Go);
        break;
      case cuedeck::control::MscCommand::Stop:
        commands.dispatch(cuedeck::control::Command::StopAll);
        break;
      case cuedeck::control::MscCommand::Resume:
        audioEngine.resumeAll();
        break;
    }
    return;
  }

  if (auto mmc = mmcDecoder.handleMessage(message))
  {
    switch (mmc->command)
    {
      case cuedeck::control::MmcCommand::Stop:
        commands.dispatch(cuedeck::control::Command::StopAll);
        statusMessage = mmcDecoder.statusText();
        break;
      case cuedeck::control::MmcCommand::Play:
        // Honesto: não dispara GO de cue; só retoma vozes em pausa.
        audioEngine.resumeAll();
        statusMessage = mmcDecoder.statusText();
        break;
      case cuedeck::control::MmcCommand::Pause:
        commands.dispatch(cuedeck::control::Command::PauseAll);
        statusMessage = mmcDecoder.statusText();
        break;
      case cuedeck::control::MmcCommand::Refused:
        // Locate/shuttle/record/deferred: só estado honesto, sem transporte.
        statusMessage = mmcDecoder.statusText();
        break;
    }
    return;
  }

  const bool wasLearning = midiRouter.isLearning();
  const auto route = midiRouter.routeMessage(message);
  if (wasLearning && ! midiRouter.isLearning())
    persistMidiBindings();

  if (route.armStandby)
  {
    const int next = scheduler.standbyIndex() + 1;
    if (next < scheduler.cueCount())
      scheduler.armStandby(next);
    return;
  }
  if (! route.command.has_value())
    return;
  commands.dispatch(*route.command);
  if (*route.command == cuedeck::control::Command::Go)
    sendGoFeedback(message, hostSec);
}
}

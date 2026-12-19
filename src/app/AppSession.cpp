#include "app/AppSession.h"
#include "app/AppPaths.h"
#include "app/Localization.h"
#include "app/UpdateService.h"
#include "app/Utf8.h"
#include "ui/TimeFormat.h"
#include "diagnostics/DebugTrace.h"
#include "persistence/ProjectPackage.h"
#include "persistence/ProjectVersionHistory.h"
#include "control/PrimaryClockLossPolicy.h"
#include "media/MediaImporter.h"
#include "media/MediaRelinker.h"
#include "plugins/BuiltinEffects.h"

#include <algorithm>
#include <cmath>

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
  appPreferences.load();
  {
    auto& loc = cuedeck::app::Localization::instance();
    loc.initialise(appPreferences.uiLanguage);
    loc.loadExternalOverrides(
        cuedeck::app::AppPaths::ensureDirectory(
            cuedeck::app::AppPaths::documentsRoot().getChildFile("locales")));
    if (loc.getLanguage() != appPreferences.uiLanguage)
      appPreferences.setUiLanguage(loc.getLanguage());
  }
  autoSaveAccumSec = 0.0;
  mediaRoot = juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo");
  demoWav = mediaRoot.getChildFile("sine_440.wav");
  demoProject = cuedeck::app::AppPaths::tempDirectory()
                  .getChildFile("cuedeck_demo_project.cuedeck");

  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  projectStore.setProject(project);
  projectStore.clearDirty();
  scheduler.setCues(project.cues);
  padBank.setPads(cuedeck::cues::PadBank::makeDemoPads());
  mediaLibrary.scanDemoFolder(mediaRoot);
  cuedeck::media::MediaLibrary::setProjectRoot(mediaRoot);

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
  cuedeck::diagnostics::DebugTrace::logLifecycle(
      "AppSession.shutdown.begin",
      "voices=" + juce::String(audioEngine.activeVoiceCount())
          + " audioOpen=" + juce::String(audioEngine.isPrimaryDeviceOpen() ? "yes" : "no")
          + " device=\"" + audioEngine.getPrimaryDeviceName() + "\""
          + " sr=" + juce::String(audioEngine.sampleRate())
          + " panicked=" + juce::String(audioEngine.isPanicked() ? "yes" : "no"),
      true);
  midiDispatchEnabled.store(false, std::memory_order_release);
  stopRemoteControl();
  sleepGuard.setShowActive(false);
  closeMidiInput();
  closeMidiOutput();
  audioEngine.shutdown();
  if (sessionLock != nullptr)
  {
    sessionLock->clearCleanly();
    sessionLock.reset();
  }
  cuedeck::diagnostics::DebugTrace::logLifecycle("AppSession.shutdown.done");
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
  // Cronómetro: Ensaio e Espetáculo — troca de modo não reinicia nem para a contagem.
  // Só Espetáculo impede suspensão; Ensaio liberta o SO.
  sleepGuard.setShowActive(next == SessionMode::Espetaculo);
}

void AppSession::tick(double deltaSec)
{
  midiClockTx.advance(deltaSec);
  maybeAutoSave(deltaSec);
  syncShowStopwatch();
}

void AppSession::syncShowStopwatch()
{
  // Ensaio e Espetáculo: 1.º GO aceite (UI / MIDI / remoto) inicia; modo não limpa o relógio.
  const auto gen = commands.lastPlayGeneration();
  if (gen > showStopwatchArmGeneration)
  {
    if (! showStopwatchStarted)
    {
      showStopwatchStarted = true;
      showStopwatchPaused = false;
      showStopwatchAccumSec = 0.0;
      showStopwatchLastTickSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    }
    showStopwatchArmGeneration = gen;
  }

  if (! showStopwatchStarted)
  {
    remoteShowStopwatch.clear();
    return;
  }

  double elapsed = showStopwatchAccumSec;
  if (! showStopwatchPaused)
  {
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    elapsed += now - showStopwatchLastTickSec;
  }
  remoteShowStopwatch = cuedeck::ui::formatDurationClock(elapsed);
}

void AppSession::toggleShowStopwatchPause()
{
  if (! showStopwatchStarted)
    return;
  if (! showStopwatchPaused)
  {
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    showStopwatchAccumSec += now - showStopwatchLastTickSec;
    showStopwatchPaused = true;
  }
  else
  {
    showStopwatchLastTickSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    showStopwatchPaused = false;
  }
  syncShowStopwatch();
}

void AppSession::resetShowStopwatch()
{
  showStopwatchStarted = false;
  showStopwatchPaused = false;
  showStopwatchAccumSec = 0.0;
  showStopwatchLastTickSec = 0.0;
  remoteShowStopwatch.clear();
  // Próximo GO aceite (gen > arm) volta a iniciar; GOs já feitos não reactivam.
  showStopwatchArmGeneration = commands.lastPlayGeneration();
}

std::vector<cuedeck::persistence::ProjectVersionHistory::Entry> AppSession::projectVersionHistory() const
{
  return cuedeck::persistence::ProjectVersionHistory::list(demoProject);
}

bool AppSession::restoreProjectVersion(const juce::File& historyEntry, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se restaura histórico de versões.");
    statusMessage = error;
    return false;
  }
  if (! cuedeck::persistence::ProjectVersionHistory::restoreEntry(demoProject, historyEntry, error))
  {
    statusMessage = error;
    return false;
  }
  if (! loadProjectFromFile(demoProject, error))
    return false;
  statusMessage = cuedeck::u8s(u8"Versão restaurada do histórico.");
  return true;
}

void AppSession::setAutoSaveEnabled(bool enabled)
{
  appPreferences.setAutoSaveEnabled(enabled);
  autoSaveAccumSec = 0.0;
  statusMessage = enabled
                    ? (cuedeck::u8s(u8"Auto-save activo: a cada ")
                       + juce::String(appPreferences.autoSaveIntervalMinutes)
                       + cuedeck::u8s(u8" min."))
                    : cuedeck::u8s(u8"Auto-save desactivado (guardar manual).");
}

void AppSession::setMediaIngestMode(const juce::String& mode)
{
  appPreferences.setMediaIngestMode(mode);
  statusMessage = mode.equalsIgnoreCase("copy")
                    ? cuedeck::u8s(u8"Média: copiar para a pasta do projecto.")
                : mode.equalsIgnoreCase("move")
                    ? cuedeck::u8s(u8"Média: mover para a pasta do projecto.")
                    : cuedeck::u8s(u8"Média: ligar por caminho absoluto (defeito).");
}

void AppSession::setAutoSaveIntervalMinutes(int minutes)
{
  appPreferences.setAutoSaveIntervalMinutes(minutes);
  autoSaveAccumSec = 0.0;
  if (appPreferences.autoSaveEnabled)
    statusMessage = cuedeck::u8s(u8"Intervalo de auto-save: ")
                    + juce::String(appPreferences.autoSaveIntervalMinutes)
                    + cuedeck::u8s(u8" min.");
}

void AppSession::maybeAutoSave(double deltaSec)
{
  if (! appPreferences.autoSaveEnabled)
  {
    autoSaveAccumSec = 0.0;
    return;
  }
  if (! projectStore.isDirty())
  {
    autoSaveAccumSec = 0.0;
    return;
  }
  // Só grava se já existir um ficheiro de projecto permanente (não scratch de temp).
  if (! demoProject.existsAsFile())
    return;
  if (demoProject.isAChildOf(AppPaths::tempDirectory()))
    return;

  autoSaveAccumSec += deltaSec;
  const double intervalSec = (double) juce::jmax(1, appPreferences.autoSaveIntervalMinutes) * 60.0;
  if (autoSaveAccumSec < intervalSec)
    return;

  autoSaveAccumSec = 0.0;
  juce::String error;
  if (saveProject(error))
    statusMessage = cuedeck::u8s(u8"Auto-save: ") + demoProject.getFileName();
  else if (error.isNotEmpty())
    statusMessage = cuedeck::u8s(u8"Auto-save falhou: ") + error;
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
  projectStore.getProjectMutable().pads = padBank.getPads();

  if (file.getFullPathName().isEmpty())
  {
    error = cuedeck::u8s(u8"Caminho de gravação vazio.");
    statusMessage = error;
    return false;
  }
  captureOutputEffectStates();
  projectStore.getProjectMutable().midiBindings = midiRouter.exportBindings();
  const auto target = cuedeck::persistence::ProjectPackage::withProjectExtension(file);
  if (! cuedeck::persistence::ProjectPackage::saveProjectOnly(projectStore, target, error))
    return false;
  demoProject = target;
  // Manter a pasta de media da sessão — o pai do .cuedeck (ex. temp/) NÃO é a biblioteca.
  if (mediaRoot.isDirectory())
    cuedeck::media::MediaLibrary::setProjectRoot(mediaRoot);
  else
    cuedeck::media::MediaLibrary::setProjectRoot(demoProject.getParentDirectory());
  recentStore.touch(demoProject);
  {
    juce::String histError;
    cuedeck::persistence::ProjectVersionHistory::pushSnapshot(demoProject, histError);
  }
  statusMessage = cuedeck::u8s(u8"Projecto guardado (só ficheiro): ") + demoProject.getFileName();
  return true;
}

bool AppSession::saveProjectWithLibrary(const juce::File& packageRootOrFile,
                                        bool asZip,
                                        juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se guarda pacote com biblioteca.");
    statusMessage = error;
    return false;
  }
  if (packageRootOrFile.getFullPathName().isEmpty())
  {
    error = cuedeck::u8s(u8"Caminho de pacote vazio.");
    statusMessage = error;
    return false;
  }

  captureOutputEffectStates();
  projectStore.getProjectMutable().midiBindings = midiRouter.exportBindings();

  cuedeck::persistence::PackageResult result;
  if (asZip)
  {
    juce::File zipFile;
    if (! cuedeck::persistence::ProjectPackage::saveProjectWithLibraryZip(
          projectStore, packageRootOrFile, result, zipFile, error))
    {
      statusMessage = error;
      return false;
    }
    demoProject = result.projectFile;
    mediaRoot = result.packageFolder.getChildFile("media");
    if (! mediaRoot.isDirectory())
      mediaRoot = result.packageFolder;
    cuedeck::media::MediaLibrary::setProjectRoot(result.packageFolder);
    mediaLibrary.scanDemoFolder(result.packageFolder);
    recentStore.touch(demoProject);
    statusMessage = cuedeck::u8s(u8"Pacote com biblioteca + ZIP: ")
                    + juce::String(result.copiedFiles) + cuedeck::u8s(u8" ficheiro(s)")
                    + (result.skippedMissing > 0
                         ? (cuedeck::u8s(u8", ") + juce::String(result.skippedMissing)
                            + cuedeck::u8s(u8" em falta"))
                         : juce::String())
                    + cuedeck::u8s(u8". ZIP: ") + zipFile.getFileName();
    return true;
  }

  if (! cuedeck::persistence::ProjectPackage::saveProjectWithLibrary(
        projectStore, packageRootOrFile, result, error))
  {
    statusMessage = error;
    return false;
  }
  demoProject = result.projectFile;
  mediaRoot = result.packageFolder.getChildFile("media");
  if (! mediaRoot.isDirectory())
    mediaRoot = result.packageFolder;
  cuedeck::media::MediaLibrary::setProjectRoot(result.packageFolder);
  mediaLibrary.scanDemoFolder(result.packageFolder);
  recentStore.touch(demoProject);
  {
    juce::String histError;
    cuedeck::persistence::ProjectVersionHistory::pushSnapshot(demoProject, histError);
  }
  statusMessage = cuedeck::u8s(u8"Pacote com biblioteca: ")
                  + juce::String(result.copiedFiles) + cuedeck::u8s(u8" media em ")
                  + result.packageFolder.getFullPathName()
                  + (result.skippedMissing > 0
                       ? (cuedeck::u8s(u8" (") + juce::String(result.skippedMissing)
                          + cuedeck::u8s(u8" em falta)"))
                       : juce::String());
  return true;
}

std::vector<cuedeck::persistence::MissingMediaEntry> AppSession::missingAudioMedia() const
{
  return cuedeck::persistence::ProjectPackage::listMissingAudio(
    projectStore.getProject(), demoProject.getParentDirectory());
}

bool AppSession::resolveMissingCueMedia(const juce::String& cueId,
                                        const juce::File& replacement,
                                        juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se substitui media em falta.");
    statusMessage = error;
    return false;
  }
  if (! cuedeck::persistence::ProjectPackage::replaceCueMediaPath(
        projectStore.getProjectMutable(), cueId, replacement, error))
  {
    statusMessage = error;
    return false;
  }
  projectStore.markDirty();
  scheduler.setCues(projectStore.getProject().cues);

  // Decisão: o resolvedor grava o novo caminho no ficheiro do projecto.
  if (demoProject.existsAsFile() || demoProject.getParentDirectory().isDirectory())
  {
    juce::String saveError;
    if (! projectStore.saveToFile(demoProject, saveError))
    {
      error = saveError.isNotEmpty()
                ? saveError
                : cuedeck::u8s(u8"Media actualizada em memória, mas falhou a gravação do projecto.");
      statusMessage = error;
      return false;
    }
  }

  statusMessage = cuedeck::u8s(u8"Media substituída e projecto gravado: ")
                  + replacement.getFileName();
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
  {
    const auto parent = demoProject.getParentDirectory();
    const auto packageMedia = parent.getChildFile("media");
    if (packageMedia.isDirectory())
    {
      mediaRoot = packageMedia;
      cuedeck::media::MediaLibrary::setProjectRoot(parent);
      mediaLibrary.scanDemoFolder(parent);
    }
    else if (mediaRoot.isDirectory())
    {
      cuedeck::media::MediaLibrary::setProjectRoot(mediaRoot);
      mediaLibrary.scanDemoFolder(mediaRoot);
    }
    else
    {
      cuedeck::media::MediaLibrary::setProjectRoot(parent);
      mediaLibrary.scanDemoFolder(parent);
    }
  }
  applyLoadedProjectState();
  recentStore.touch(file);
  const auto missing = missingAudioMedia();
  statusMessage = cuedeck::u8s(u8"Projecto reaberto (sem autoplay).");
  if (const int fromSchema = projectStore.lastLoadMigratedFromSchema(); fromSchema > 0)
  {
    statusMessage += cuedeck::u8s(u8" Schema migrado de v")
                     + juce::String(fromSchema) + cuedeck::u8s(u8" para v")
                     + juce::String(cuedeck::persistence::kProjectSchemaCurrent)
                     + cuedeck::u8s(u8" (grave para actualizar o ficheiro).");
  }
  if (! missing.empty())
    statusMessage += cuedeck::u8s(u8" ") + juce::String((int) missing.size())
                     + cuedeck::u8s(u8" ficheiro(s) de media em falta.");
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
  projectStore.setProject(project);
  projectStore.markDirty();
  padBank.setPads(cuedeck::cues::PadBank::makeDemoPads());
  demoProject = cuedeck::app::AppPaths::tempDirectory()
                  .getChildFile("cuedeck_demo_project.cuedeck");
  mediaRoot = juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo");
  demoWav = mediaRoot.getChildFile("sine_440.wav");
  mediaLibrary.scanDemoFolder(mediaRoot);
  cuedeck::media::MediaLibrary::setProjectRoot(mediaRoot);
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
  projectStore.setProject(project);
  projectStore.markDirty();
  demoProject = cuedeck::app::AppPaths::tempDirectory()
                  .getChildFile("cuedeck_blank_project.cuedeck");
  // Biblioteca vazia e gravável — não misturar com assets/demo.
  mediaRoot = cuedeck::app::AppPaths::ensureDirectory(
      cuedeck::app::AppPaths::tempDirectory().getChildFile("cuedeck_blank_media"));
  cuedeck::app::AppPaths::ensureDirectory(mediaRoot.getChildFile("imported"));
  mediaLibrary.scanDemoFolder(mediaRoot);
  cuedeck::media::MediaLibrary::setProjectRoot(mediaRoot);
  // Grelha de pads vazia (18 slots = 2×3×3) — disparo tátil disponível; media depois.
  {
    std::vector<cuedeck::cues::PadDefinition> blankPads;
    blankPads.reserve(18);
    for (int i = 0; i < 18; ++i)
    {
      cuedeck::cues::PadDefinition p;
      p.number = i + 1;
      p.name = "Pad " + juce::String(i + 1);
      p.busId = "bus.pa";
      p.colourHex = "354152";
      p.durationSec = 0.0;
      p.outputLabel = "PA";
      blankPads.push_back(std::move(p));
    }
    padBank.setPads(std::move(blankPads));
  }
  applyLoadedProjectState();
  statusMessage = cuedeck::u8s(
      u8"Projecto vazio (biblioteca vazia). Importe áudio ou use Guardar como…");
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
  applyNewCueDefaults(id);
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(id);
  statusMessage = cuedeck::u8s(u8"Nova cue Áudio criada (sem ficheiro).");
  error.clear();
  return id;
}

juce::String AppSession::insertBlankAudioCueAt(int insertAt, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se criam cues.");
    statusMessage = error;
    return {};
  }
  const auto id = projectStore.insertBlankAudioCueAt(insertAt);
  applyNewCueDefaults(id);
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
  statusMessage = cuedeck::u8s(u8"Wait inserida (")
                  + cuedeck::ui::formatDurationClock(durationSec) + ").";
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
  projectStore.renumberCuesSequential();
  const auto standbyId = scheduler.standbyCue() != nullptr ? scheduler.standbyCue()->id : juce::String();
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(cueId);
  if (standbyId.isNotEmpty())
    scheduler.armStandbyById(standbyId);
  statusMessage = cuedeck::u8s(u8"Cue reordenada e renumerada.");
  error.clear();
  return true;
}

bool AppSession::moveCueToIndex(const juce::String& cueId, int newIndex, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se reordenam cues.");
    statusMessage = error;
    return false;
  }
  if (! projectStore.moveCueToIndex(cueId, newIndex))
  {
    error = cuedeck::u8s(u8"Não foi possível mover a cue.");
    statusMessage = error;
    return false;
  }
  projectStore.renumberCuesSequential();
  const auto standbyId = scheduler.standbyCue() != nullptr ? scheduler.standbyCue()->id : juce::String();
  scheduler.setCues(projectStore.getProject().cues);
  scheduler.selectById(cueId);
  if (standbyId.isNotEmpty())
    scheduler.armStandbyById(standbyId);
  statusMessage = cuedeck::u8s(u8"Cue reordenada e renumerada.");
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
    error = cuedeck::u8s(u8"Em Espetáculo não se altera o modo de entrada.");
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
  juce::String entryLabel = transition;
  if (transition.isEmpty() || transition.equalsIgnoreCase("Manual") || transition.equalsIgnoreCase("GO"))
    entryLabel = cuedeck::tr("cues.entry.go", u8"GO");
  else if (transition.equalsIgnoreCase("AutoFollow") || transition.equalsIgnoreCase("Follow")
           || transition.equalsIgnoreCase("Auto-segue"))
    entryLabel = cuedeck::tr("cues.entry.follow", u8"Follow");
  else if (transition.equalsIgnoreCase("AutoContinue") || transition.equalsIgnoreCase("Continue")
           || transition.equalsIgnoreCase("Auto-continua"))
    entryLabel = cuedeck::tr("cues.entry.continue", u8"Continue");
  statusMessage = cuedeck::tr("cues.entry", u8"Entrada") + ": " + entryLabel;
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
  snap.appVersion = UpdateService::currentVersion();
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
    case SessionMode::Ensaio:
    default: snap.sessionMode = "Ensaio"; break;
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
    snap.vstProbeStatus = stateLabel + cuedeck::u8s(u8" — ") + juce::String(probe.detail)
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
                          + (b.command.isNotEmpty()
                               ? (cuedeck::u8s(u8" → ") + b.command)
                               : cuedeck::u8s(u8" → armStandby")));
  }

  const auto dir = AppPaths::documentsRoot();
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
  text << cuedeck::u8s(u8"Nº\tTipo\tNome\tCor\tNotas\tEntrada\tDuração_s\tMedia\n");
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

  const auto dir = AppPaths::documentsRoot();
  if (! dir.isDirectory())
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

  const auto dir = AppPaths::documentsRoot();
  if (! dir.isDirectory())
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
  {
    const auto& pads = projectStore.getProject().pads;
    if (! pads.empty())
      padBank.setPads(pads);
    else if (padBank.getPads().empty())
      padBank.setPads(cuedeck::cues::PadBank::makeDemoPads());
  }
  audioEngine.setBuses(projectStore.getProject().buses);
  audioEngine.setRouting(projectStore.getProject().routing);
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
  juce::String deviceError;
  applyAudioSettings(projectStore.getProject().sampleRate,
                     projectStore.getProject().bufferSize,
                     deviceError);
  tcClock.clearLock();
  if (! wasDirty) projectStore.clearDirty();
}

bool AppSession::playMediaRelative(const juce::String& relativePath,
                                   const juce::String& busId,
                                   const juce::String& voiceLabel,
                                   juce::String& error,
                                   double gainDb, const juce::String& voiceId,
                                   bool loop)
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

  cuedeck::audio::PlayRegion region;
  region.loop = loop;
  const bool ok = audioEngine.playFile(path, busId, voiceLabel, gainDb, voiceId, region, error);
  if (! ok)
    statusMessage = error;
  return ok;
}

bool AppSession::chooseAndImport(juce::String& relativeOut, juce::String& error)
{
  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Importar áudio"),
    juce::File(),
    cuedeck::media::MediaImporter::fileChooserWildcard());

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

  if (! source.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro de origem inexistente.");
    statusMessage = error;
    return false;
  }

  if (! cuedeck::media::MediaImporter::isSupportedExtension(source.getFileExtension()))
  {
    error = cuedeck::u8s(u8"Extensão não suportada (wav/aiff/flac/mp3/ogg/mp4/m4a/…).");
    statusMessage = error;
    return false;
  }

  const auto cueId = cue->id;
  const auto mode = appPreferences.mediaIngestMode.trim().toLowerCase();
  juce::File absolute = source;

  // Defeito: ligação por caminho absoluto (qualquer pasta / disco).
  // copy/move: trazer o ficheiro para media/imported do projecto.
  if (mode == "copy" || mode == "move")
  {
    const auto destDir = mediaRoot.getChildFile("imported");
    juce::String relative;
    juce::File dest;
    if (! cuedeck::media::MediaImporter::importFile(source, destDir, relative, error, &dest,
                                                   mode == "move"))
    {
      statusMessage = error;
      return false;
    }
    absolute = dest.existsAsFile() ? dest : cuedeck::media::MediaLibrary::resolvePath(relative);
    mediaLibrary.scanDemoFolder(mediaRoot);
  }

  absolute = juce::File(absolute.getFullPathName());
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
    // Sempre gravar absoluto — leitura independente da pasta do projecto.
    c.mediaPath = absolute.getFullPathName();
    if (duration > 0.0)
      c.durationSec = duration;
    projectStore.markDirty();
    scheduler.setCues(projectStore.getProject().cues);
    scheduler.selectById(c.id);
    const auto modeLabel = mode == "copy" ? cuedeck::u8s(u8" (copiado)")
                         : mode == "move" ? cuedeck::u8s(u8" (movido)")
                                          : cuedeck::u8s(u8" (ligado)");
    statusMessage = "Cue " + c.number + cuedeck::u8s(u8" → ") + absolute.getFileName() + modeLabel;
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

bool AppSession::importLibraryFolder(const juce::File& folder, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A importação está bloqueada em Espetáculo.");
    return false;
  }
  if (! folder.isDirectory())
  {
    error = cuedeck::u8s(u8"Pasta inválida.");
    return false;
  }
  const auto paths = cuedeck::media::MediaImporter::collectAudioFilesInFolder(folder);
  if (paths.isEmpty())
  {
    error = cuedeck::u8s(u8"Nenhum ficheiro de áudio suportado nesta pasta.");
    return false;
  }
  return importLibraryFiles(paths, error);
}

namespace
{
juce::String relativeUnderMediaRoot(const juce::File& mediaRootDir, const juce::File& file)
{
  if (! mediaRootDir.isDirectory() || ! file.existsAsFile())
    return {};
  return file.getRelativePathFrom(mediaRootDir).replaceCharacter('\\', '/');
}

void retargetCueMediaPaths(cuedeck::persistence::ProjectStore& store,
                           const juce::String& oldRel,
                           const juce::String& newRel)
{
  if (oldRel.isEmpty() || newRel.isEmpty() || oldRel == newRel)
    return;
  for (auto& cue : store.getProjectMutable().cues)
  {
    if (cue.mediaPath == oldRel)
      cue.mediaPath = newRel;
  }
}
}

bool AppSession::renameLibraryMedia(const juce::String& relativePath,
                                    const juce::String& newBaseName,
                                    juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A biblioteca está bloqueada em Espetáculo.");
    return false;
  }
  auto name = newBaseName.trim();
  for (const auto bad : { "/", "\\", ":", "*", "?", "\"", "<", ">", "|" })
    name = name.removeCharacters(bad);
  if (name.isEmpty())
  {
    error = cuedeck::u8s(u8"Nome inválido.");
    return false;
  }

  const auto src = cuedeck::media::MediaLibrary::resolvePath(relativePath);
  if (! src.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro não encontrado na biblioteca.");
    return false;
  }
  const auto dest = src.getSiblingFile(name + src.getFileExtension());
  if (dest.existsAsFile())
  {
    error = cuedeck::u8s(u8"Já existe um ficheiro com esse nome.");
    return false;
  }
  if (! src.moveFileTo(dest))
  {
    error = cuedeck::u8s(u8"Falha ao renomear o ficheiro.");
    return false;
  }

  const auto newRel = relativeUnderMediaRoot(mediaRoot, dest);
  retargetCueMediaPaths(projectStore, relativePath, newRel.isNotEmpty() ? newRel : dest.getFullPathName());
  mediaLibrary.scanDemoFolder(mediaRoot);
  scheduler.setCues(projectStore.getProject().cues);
  statusMessage = cuedeck::u8s(u8"Ficheiro renomeado na biblioteca.");
  return true;
}

bool AppSession::deleteLibraryMedia(const juce::String& relativePath, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A biblioteca está bloqueada em Espetáculo.");
    return false;
  }
  const auto src = cuedeck::media::MediaLibrary::resolvePath(relativePath);
  if (! src.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro não encontrado na biblioteca.");
    return false;
  }
  if (! src.deleteFile())
  {
    error = cuedeck::u8s(u8"Falha ao apagar o ficheiro.");
    return false;
  }
  for (auto& cue : projectStore.getProjectMutable().cues)
  {
    if (cue.mediaPath == relativePath)
      cue.mediaPath.clear();
  }
  mediaLibrary.scanDemoFolder(mediaRoot);
  scheduler.setCues(projectStore.getProject().cues);
  statusMessage = cuedeck::u8s(u8"Ficheiro apagado da biblioteca.");
  return true;
}

bool AppSession::duplicateLibraryMedia(const juce::String& relativePath, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A biblioteca está bloqueada em Espetáculo.");
    return false;
  }
  const auto src = cuedeck::media::MediaLibrary::resolvePath(relativePath);
  if (! src.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro não encontrado na biblioteca.");
    return false;
  }

  auto dest = src.getSiblingFile(src.getFileNameWithoutExtension() + "_copia" + src.getFileExtension());
  int n = 2;
  while (dest.existsAsFile() && n < 100)
  {
    dest = src.getSiblingFile(src.getFileNameWithoutExtension() + "_copia" + juce::String(n)
                              + src.getFileExtension());
    ++n;
  }
  if (! src.copyFileTo(dest))
  {
    error = cuedeck::u8s(u8"Falha ao duplicar o ficheiro.");
    return false;
  }
  mediaLibrary.scanDemoFolder(mediaRoot);
  statusMessage = cuedeck::u8s(u8"Ficheiro duplicado na biblioteca.");
  return true;
}

bool AppSession::deleteLibraryMediaBatch(const juce::StringArray& relativePaths, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A biblioteca está bloqueada em Espetáculo.");
    return false;
  }
  int ok = 0;
  juce::StringArray failures;
  for (const auto& path : relativePaths)
  {
    juce::String oneError;
    if (deleteLibraryMedia(path, oneError))
      ++ok;
    else if (oneError.isNotEmpty())
      failures.add(juce::File(path).getFileName() + ": " + oneError);
  }
  error = failures.joinIntoString("\n");
  if (ok > 0)
    statusMessage = juce::String(ok) + cuedeck::u8s(u8" ficheiro(s) apagado(s) da biblioteca.");
  return ok > 0;
}

bool AppSession::duplicateLibraryMediaBatch(const juce::StringArray& relativePaths, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A biblioteca está bloqueada em Espetáculo.");
    return false;
  }
  int ok = 0;
  juce::StringArray failures;
  for (const auto& path : relativePaths)
  {
    juce::String oneError;
    if (duplicateLibraryMedia(path, oneError))
      ++ok;
    else if (oneError.isNotEmpty())
      failures.add(juce::File(path).getFileName() + ": " + oneError);
  }
  error = failures.joinIntoString("\n");
  if (ok > 0)
    statusMessage = juce::String(ok) + cuedeck::u8s(u8" ficheiro(s) duplicado(s) na biblioteca.");
  return ok > 0;
}

bool AppSession::replaceLibraryMedia(const juce::String& relativePath,
                                     const juce::File& replacement,
                                     juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"A biblioteca está bloqueada em Espetáculo.");
    return false;
  }
  if (relativePath.isEmpty())
  {
    error = cuedeck::u8s(u8"Nenhum ficheiro seleccionado.");
    return false;
  }
  const auto dest = cuedeck::media::MediaLibrary::resolvePath(relativePath);
  if (! dest.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro não encontrado na biblioteca.");
    return false;
  }
  if (! replacement.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro de substituição inexistente.");
    return false;
  }
  if (! cuedeck::media::MediaImporter::isSupportedExtension(replacement.getFileExtension()))
  {
    error = cuedeck::u8s(u8"Extensão não suportada.");
    return false;
  }
  juce::String probeError;
  double duration = 0.0;
  if (! cuedeck::media::MediaLibrary::probeReadable(replacement, duration, probeError))
  {
    error = probeError.isNotEmpty() ? probeError
                                    : cuedeck::u8s(u8"Não foi possível ler o ficheiro de substituição.");
    return false;
  }

  // Cópia para um temporário no mesmo directório, depois troca atómica via rename.
  const auto tmp = dest.getSiblingFile(dest.getFileNameWithoutExtension() + ".replace_tmp"
                                       + dest.getFileExtension());
  if (tmp.existsAsFile())
    tmp.deleteFile();
  if (! replacement.copyFileTo(tmp))
  {
    error = cuedeck::u8s(u8"Falha ao copiar o ficheiro de substituição.");
    return false;
  }
  if (! dest.deleteFile() || ! tmp.moveFileTo(dest))
  {
    if (tmp.existsAsFile())
      tmp.deleteFile();
    error = cuedeck::u8s(u8"Falha ao substituir o ficheiro na biblioteca.");
    return false;
  }

  mediaLibrary.scanDemoFolder(mediaRoot);
  scheduler.setCues(projectStore.getProject().cues);
  projectStore.markDirty();
  statusMessage = cuedeck::u8s(u8"Ficheiro substituído na biblioteca (cues mantêm o caminho).");
  return true;
}

bool AppSession::addOutputEffect(const juce::String& busId, const juce::String& path,
                                 const juce::String& name, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se editam efeitos.");
    return false;
  }
  const auto trimmedPath = path.trim();
  const bool builtin = cuedeck::plugins::isBuiltinEffectId(trimmedPath);
  juce::File file;
  if (! builtin)
  {
    file = juce::File(trimmedPath);
    if (! juce::File::isAbsolutePath(trimmedPath) || ! file.exists() || ! file.hasFileExtension("vst3"))
    {
      error = cuedeck::u8s(u8"Indique o caminho absoluto de um VST3 existente.");
      return false;
    }
  }
  captureOutputEffectStates();
  for (auto& bus : projectStore.getProjectMutable().buses)
    if (bus.id == busId)
    {
      cuedeck::persistence::PluginDefinition effect;
      effect.id = juce::Uuid().toString();
      effect.name = name.trim().isNotEmpty() ? name.trim()
                   : (builtin ? trimmedPath.fromLastOccurrenceOf("/", false, false) : file.getFileNameWithoutExtension());
      effect.pluginIdentifier = builtin ? trimmedPath : file.getFullPathName();
      effect.enabled = true;
      const auto addedName = effect.name;
      bus.pluginChain.plugins.push_back(std::move(effect));
      projectStore.markDirty();
      cuedeck::diagnostics::DebugTrace::log(
        cuedeck::diagnostics::DebugCategory::Projeto,
        cuedeck::u8s(u8"Importado efeito «") + addedName
          + cuedeck::u8s(u8"» no master ") + busId + ".");
      audioEngine.setBuses(projectStore.getProject().buses);
      return true;
    }
  error = cuedeck::u8s(u8"Saída não encontrada.");
  return false;
}

bool AppSession::removeOutputEffect(const juce::String& busId, int effectIndex, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se editam efeitos.");
    return false;
  }
  captureOutputEffectStates();
  for (auto& bus : projectStore.getProjectMutable().buses)
    if (bus.id == busId)
    {
      auto& effects = bus.pluginChain.plugins;
      if (juce::isPositiveAndBelow(effectIndex, (int) effects.size()))
      {
        effects.erase(effects.begin() + effectIndex);
        projectStore.markDirty();
        audioEngine.setBuses(projectStore.getProject().buses);
        return true;
      }
      break;
    }
  error = cuedeck::u8s(u8"Efeito ou saída não encontrado.");
  return false;
}

bool AppSession::setOutputEffectEnabled(const juce::String& busId, int effectIndex, bool enabled,
                                        juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se editam efeitos.");
    return false;
  }
  captureOutputEffectStates();
  for (auto& bus : projectStore.getProjectMutable().buses)
    if (bus.id == busId)
    {
      auto& effects = bus.pluginChain.plugins;
      if (! juce::isPositiveAndBelow(effectIndex, (int) effects.size()))
        break;
      if (effects[(size_t) effectIndex].enabled == enabled)
        return true;
      effects[(size_t) effectIndex].enabled = enabled;
      projectStore.markDirty();
      audioEngine.setBuses(projectStore.getProject().buses);
      return true;
    }
  error = cuedeck::u8s(u8"Efeito ou saída não encontrado.");
  return false;
}

bool AppSession::moveOutputEffect(const juce::String& busId, int effectIndex, int delta, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se editam efeitos.");
    return false;
  }
  if (delta != -1 && delta != 1)
  {
    error = cuedeck::u8s(u8"Deslocamento de efeito inválido.");
    return false;
  }
  captureOutputEffectStates();
  for (auto& bus : projectStore.getProjectMutable().buses)
    if (bus.id == busId)
    {
      auto& effects = bus.pluginChain.plugins;
      const int target = effectIndex + delta;
      if (! juce::isPositiveAndBelow(effectIndex, (int) effects.size())
          || ! juce::isPositiveAndBelow(target, (int) effects.size()))
      {
        error = cuedeck::u8s(u8"Não é possível reordenar o efeito nessa posição.");
        return false;
      }
      std::swap(effects[(size_t) effectIndex], effects[(size_t) target]);
      projectStore.markDirty();
      audioEngine.setBuses(projectStore.getProject().buses);
      return true;
    }
  error = cuedeck::u8s(u8"Efeito ou saída não encontrado.");
  return false;
}

void AppSession::captureOutputEffectStates()
{
  audioEngine.capturePluginStatesInto(projectStore.getProjectMutable().buses);
}

bool AppSession::configureOutput(const juce::String& busId, const juce::String& name,
                                  const juce::String& endpoint, const juce::String& device,
                                  int leftChannel, int rightChannel, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo || name.trim().isEmpty())
  {
    error = cuedeck::u8s(u8"Defina um nome em modo Ensaio.");
    return false;
  }
  auto& project = projectStore.getProjectMutable();
  auto bus = std::find_if(project.buses.begin(), project.buses.end(), [&](const auto& item) { return item.id == busId; });
  if (bus == project.buses.end()) return false;

  const int masterIndex = audioEngine.masterSlotIndex();
  const auto resolvedEndpoint = endpoint.isEmpty()
                                  ? juce::String()
                                  : cuedeck::persistence::migrateEndpointId(endpoint, masterIndex);
  const bool isSlot = resolvedEndpoint.startsWith("dev.slot.");
  if (endpoint.isNotEmpty() && ! isSlot)
  {
    error = cuedeck::u8s(u8"Endpoint inválido. Use um slot activo (dev.slot.N).");
    return false;
  }

  int slotIndex = -1;
  if (isSlot)
  {
    slotIndex = resolvedEndpoint.fromFirstOccurrenceOf("dev.slot.", false, false).getIntValue();
    if (! juce::isPositiveAndBelow(slotIndex, cuedeck::persistence::kMaxDeviceSlots))
    {
      error = cuedeck::u8s(u8"Índice de slot inválido.");
      return false;
    }
    const int channels = audioEngine.getSlotOutputChannelCount(slotIndex);
    if (channels <= 0)
    {
      error = cuedeck::u8s(u8"Slot fechado. Abra o dispositivo em Definições antes de atribuir canais.");
      return false;
    }
    if (leftChannel < 0 || rightChannel < 0 || leftChannel >= channels || rightChannel >= channels)
    {
      error = cuedeck::u8s(u8"Canais indisponíveis. Escolha canais activos do dispositivo desse slot.");
      return false;
    }
    if (slotIndex == masterIndex)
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
  }

  const auto deviceLabel = isSlot
                             ? (audioEngine.getSlotDeviceName(slotIndex).isNotEmpty()
                                  ? audioEngine.getSlotDeviceName(slotIndex)
                                  : device)
                             : juce::String(cuedeck::u8s(u8"Sem dispositivo"));
  bus->name = name.trim();
  bus->deviceLabel = deviceLabel;
  auto route = std::find_if(project.routing.begin(), project.routing.end(), [&](const auto& item) { return item.busId == busId; });
  const cuedeck::persistence::RoutingEntry entry {
    busId,
    resolvedEndpoint,
    deviceLabel,
    resolvedEndpoint.isEmpty() ? std::vector<int>{} : std::vector<int>{ leftChannel, rightChannel }
  };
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
    cuedeck::media::MediaImporter::fileChooserWildcard());

  if (! chooser->browseForFileToOpen())
  {
    error = cuedeck::u8s(u8"Importação cancelada.");
    statusMessage = error;
    return false;
  }

  return assignFileToSelectedCue(chooser->getResult(), error);
}

void AppSession::persistPads()
{
  projectStore.getProjectMutable().pads = padBank.getPads();
  projectStore.markDirty();
}

void AppSession::applyNewCueDefaults(const juce::String& cueId)
{
  if (cueId.isEmpty())
    return;
  for (auto& c : projectStore.getProjectMutable().cues)
  {
    if (c.id != cueId)
      continue;

    const auto& prefs = appPreferences;
    auto transition = prefs.defaultCueTransition.trim();
    if (! (transition.equalsIgnoreCase("Manual")
           || transition.equalsIgnoreCase("AutoContinue")
           || transition.equalsIgnoreCase("AutoFollow")
           || transition.equalsIgnoreCase("Time")))
      transition = "Manual";

    c.transition = transition;
    c.fadeInSec = juce::jmax(0.0, prefs.defaultCueFadeInSec);
    c.fadeOutSec = juce::jmax(0.0, prefs.defaultCueFadeOutSec);
    c.fadeSec = c.fadeOutSec;
    // Volume da cue nova = ganho predefinido (inspector / CueScheduler usam gainDb).
    c.gainDb = juce::jlimit(-120.0, 24.0, prefs.defaultCueGainDb);
    c.loop = prefs.defaultCueLoop;
    projectStore.markDirty();
    bumpRemoteProjectRevision();
    return;
  }
}

bool AppSession::updatePadGainDb(int padNumber, double gainDb, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se altera o ganho dos pads.");
    statusMessage = error;
    return false;
  }
  auto* pad = padBank.findByNumberMutable(padNumber);
  if (pad == nullptr)
  {
    error = cuedeck::u8s(u8"Pad inexistente.");
    statusMessage = error;
    return false;
  }
  pad->gainDb = juce::jlimit(-60.0, 12.0, gainDb);
  persistPads();
  bumpRemoteProjectRevision();
  statusMessage = cuedeck::u8s(u8"Ganho do pad actualizado.");
  return true;
}

bool AppSession::triggerPad(int padNumber, juce::String& error)
{
  error.clear();
  const auto* pad = padBank.findByNumber(padNumber);
  if (pad == nullptr)
  {
    error = cuedeck::u8s(u8"Pad inexistente.");
    return false;
  }
  if (pad->mediaPath.isEmpty())
  {
    error = cuedeck::u8s(u8"Pad sem media.");
    return false;
  }
  if (audioEngine.isPanicked())
  {
    error = cuedeck::u8s(u8"Motor em PANIC; rearme necessário.");
    return false;
  }

  const auto voiceId = "pad:" + juce::String(pad->number);
  using cuedeck::cues::PadMode;
  if (pad->mode == PadMode::Restart || pad->mode == PadMode::WhileHeld)
    audioEngine.stopCue(voiceId);
  else if (pad->mode == PadMode::Toggle)
  {
    for (const auto& v : audioEngine.getVoiceSnapshots())
    {
      if (v.cueId == voiceId && (v.playing || v.paused))
      {
        audioEngine.stopCue(voiceId);
        return true; // parado — sucesso sem nova reprodução
      }
    }
  }

  return playMediaRelative(pad->mediaPath, pad->busId,
                           "Pad " + juce::String(pad->number) + cuedeck::u8s(u8" · ") + pad->name,
                           error, pad->gainDb, voiceId, pad->loop);
}

void AppSession::releasePad(int padNumber)
{
  const auto* pad = padBank.findByNumber(padNumber);
  if (pad == nullptr || pad->mode != cuedeck::cues::PadMode::WhileHeld)
    return;
  audioEngine.stopCue("pad:" + juce::String(pad->number));
}

bool AppSession::importAudioForPad(int padNumber, juce::String& error)
{
  juce::String relative;
  if (! chooseAndImport(relative, error))
    return false;
  return assignLibraryPathToPad(padNumber, relative, error);
}

bool AppSession::assignLibraryPathToPad(int padNumber,
                                        const juce::String& relativePath,
                                        juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se atribui media aos pads.");
    return false;
  }
  if (relativePath.isEmpty())
  {
    error = cuedeck::u8s(u8"Caminho de media vazio.");
    return false;
  }
  const auto file = resolveMedia(relativePath);
  if (! file.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro em falta: ") + relativePath;
    return false;
  }

  auto pads = padBank.getPads();
  bool found = false;
  for (auto& p : pads)
  {
    if (p.number != padNumber)
      continue;
    p.mediaPath = relativePath;
    p.name = file.getFileNameWithoutExtension();
    for (const auto& entry : mediaLibrary.getEntries())
    {
      if (entry.relativePath == relativePath && entry.durationSec > 0.0)
      {
        p.durationSec = entry.durationSec;
        break;
      }
    }
    found = true;
    statusMessage = "Pad " + juce::String(p.number) + cuedeck::u8s(u8" → ") + file.getFileName();
    break;
  }
  if (! found)
  {
    error = cuedeck::u8s(u8"Pad inválido.");
    return false;
  }
  padBank.setPads(std::move(pads));
  persistPads();
  return true;
}

bool AppSession::clearPadMedia(int padNumber, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se altera media dos pads.");
    return false;
  }
  auto pads = padBank.getPads();
  bool found = false;
  for (auto& p : pads)
  {
    if (p.number != padNumber)
      continue;
    p.mediaPath.clear();
    found = true;
    statusMessage = cuedeck::u8s(u8"Media removida do pad ") + juce::String(padNumber);
    break;
  }
  if (! found)
  {
    error = cuedeck::u8s(u8"Pad inválido.");
    return false;
  }
  padBank.setPads(std::move(pads));
  persistPads();
  return true;
}

bool AppSession::updatePadMode(int padNumber, cuedeck::cues::PadMode mode, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram os pads.");
    return false;
  }
  auto* p = padBank.findByNumberMutable(padNumber);
  if (p == nullptr)
  {
    error = cuedeck::u8s(u8"Pad inválido.");
    return false;
  }
  p->mode = mode;
  persistPads();
  statusMessage = cuedeck::u8s(u8"Modo do pad actualizado.");
  return true;
}

bool AppSession::updatePadLoop(int padNumber, bool loop, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram os pads.");
    return false;
  }
  auto* p = padBank.findByNumberMutable(padNumber);
  if (p == nullptr)
  {
    error = cuedeck::u8s(u8"Pad inválido.");
    return false;
  }
  p->loop = loop;
  persistPads();
  statusMessage = loop ? cuedeck::u8s(u8"Pad em loop.") : cuedeck::u8s(u8"Pad one-shot.");
  return true;
}

bool AppSession::updatePadName(int padNumber, const juce::String& name, juce::String& error)
{
  error.clear();
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram os pads.");
    return false;
  }
  const auto trimmed = name.trim();
  if (trimmed.isEmpty())
  {
    error = cuedeck::u8s(u8"Nome vazio.");
    return false;
  }
  auto* p = padBank.findByNumberMutable(padNumber);
  if (p == nullptr)
  {
    error = cuedeck::u8s(u8"Pad inválido.");
    return false;
  }
  p->name = trimmed;
  persistPads();
  statusMessage = cuedeck::u8s(u8"Nome do pad actualizado.");
  return true;
}

bool AppSession::applyAudioSettings(int sampleRate, int bufferSize,
                                    const juce::String& deviceName, juce::String& error)
{
  auto& project = projectStore.getProjectMutable();
  if (project.deviceSlots.empty())
  {
    cuedeck::persistence::DeviceSlotDefinition slot;
    slot.id = cuedeck::persistence::deviceSlotId(0);
    slot.enabled = true;
    slot.isMasterClock = true;
    slot.deviceName = deviceName;
    project.deviceSlots = { slot };
    while ((int) project.deviceSlots.size() < cuedeck::persistence::kMaxDeviceSlots)
    {
      cuedeck::persistence::DeviceSlotDefinition extra;
      extra.id = cuedeck::persistence::deviceSlotId((int) project.deviceSlots.size());
      project.deviceSlots.push_back(std::move(extra));
    }
  }
  else
  {
    for (auto& slot : project.deviceSlots)
      if (slot.isMasterClock)
      {
        slot.deviceName = deviceName;
        slot.enabled = deviceName.isNotEmpty();
        break;
      }
  }
  return applyAudioSettings(sampleRate, bufferSize, error);
}

bool AppSession::applyAudioSettings(int sampleRate, int bufferSize, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram dispositivos nem o buffer.");
    statusMessage = error;
    return false;
  }

  auto& project = projectStore.getProjectMutable();
  project.sampleRate = sampleRate;
  project.bufferSize = bufferSize;

  int masters = 0;
  for (const auto& slot : project.deviceSlots)
    if (slot.isMasterClock)
      ++masters;
  if (masters != 1 || project.deviceSlots.size() != (size_t) cuedeck::persistence::kMaxDeviceSlots)
  {
    error = cuedeck::u8s(u8"Configuração de slots inválida: exactamente um master clock em 4 slots.");
    statusMessage = error;
    return false;
  }

  juce::StringArray usedNames;
  for (const auto& slot : project.deviceSlots)
  {
    if (! slot.enabled || slot.deviceName.isEmpty())
      continue;
    if (usedNames.contains(slot.deviceName))
    {
      error = cuedeck::u8s(u8"Dois slots não podem usar o mesmo dispositivo «")
              + slot.deviceName + cuedeck::u8s(u8"». Sem fallback.");
      statusMessage = error;
      return false;
    }
    usedNames.add(slot.deviceName);
  }

  juce::String applyError;
  if (! audioEngine.applyDeviceSlots(project.deviceSlots, sampleRate, bufferSize, applyError))
  {
    error = applyError;
    statusMessage = error;
    return false;
  }
  if (applyError.isNotEmpty())
  {
    // Master aberto; satélite falhou — aviso, sem reescrever routing.
    error = applyError;
    statusMessage = applyError;
  }

  for (auto& route : project.routing)
  {
    route.deviceEndpointId = cuedeck::persistence::migrateEndpointId(route.deviceEndpointId,
                                                                     audioEngine.masterSlotIndex());
    if (route.deviceEndpointId.startsWith("dev.slot."))
    {
      const int idx = route.deviceEndpointId.fromFirstOccurrenceOf("dev.slot.", false, false).getIntValue();
      const auto name = audioEngine.getSlotDeviceName(idx);
      if (name.isNotEmpty())
        route.deviceLabel = name;
    }
  }

  projectStore.markDirty();
  audioEngine.setBuses(project.buses);
  audioEngine.setRouting(project.routing);
  if (applyError.isEmpty())
    statusMessage = cuedeck::u8s(u8"Áudio aplicado: ") + juce::String(sampleRate) + " Hz, buffer "
                    + juce::String(bufferSize);
  return true;
}

bool AppSession::configureDeviceSlot(int slotIndex,
                                     bool enabled,
                                     const juce::String& deviceName,
                                     int openChannelCount,
                                     juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se alteram dispositivos.");
    statusMessage = error;
    return false;
  }
  auto& project = projectStore.getProjectMutable();
  if (! juce::isPositiveAndBelow(slotIndex, (int) project.deviceSlots.size()))
  {
    error = cuedeck::u8s(u8"Slot inválido.");
    return false;
  }
  auto& slot = project.deviceSlots[(size_t) slotIndex];
  slot.enabled = enabled;
  slot.deviceName = deviceName;
  slot.openChannelCount = openChannelCount;
  if (slot.isMasterClock && ! enabled)
  {
    error = cuedeck::u8s(u8"O master clock tem de estar activo. Escolha outro master antes de desactivar.");
    return false;
  }
  projectStore.markDirty();
  return applyAudioSettings(project.sampleRate, project.bufferSize, error);
}

bool AppSession::setMasterClockSlot(int slotIndex, juce::String& error)
{
  if (sessionMode == SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se altera o master clock.");
    statusMessage = error;
    return false;
  }
  auto& project = projectStore.getProjectMutable();
  if (! juce::isPositiveAndBelow(slotIndex, (int) project.deviceSlots.size()))
  {
    error = cuedeck::u8s(u8"Slot inválido.");
    return false;
  }
  for (int i = 0; i < (int) project.deviceSlots.size(); ++i)
  {
    project.deviceSlots[(size_t) i].isMasterClock = (i == slotIndex);
    if (i == slotIndex)
      project.deviceSlots[(size_t) i].enabled = true;
  }
  projectStore.markDirty();
  return applyAudioSettings(project.sampleRate, project.bufferSize, error);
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
  const auto directory = AppPaths::ensureDirectory(AppPaths::documentsRoot().getChildFile("Recordings"));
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

void AppSession::ensureRemoteSessionId()
{
  if (remoteSessionId.isNotEmpty())
    return;
  remoteSessionId = cuedeck::remote::RemoteControlApi::generateAccessToken();
}

void AppSession::bumpRemoteProjectRevision()
{
  ++remoteProjectRevision;
  ++remoteCatalogRevision;
}

void AppSession::wireRemoteControlHandlers()
{
  remoteApi.setStateProvider([this]() -> cuedeck::remote::RemoteStateSnapshot
  {
    if (juce::MessageManager::getInstance()->isThisTheMessageThread())
      return buildRemoteStateSnapshot();

    auto snap = std::make_shared<cuedeck::remote::RemoteStateSnapshot>();
    auto done = std::make_shared<juce::WaitableEvent>();
    juce::MessageManager::callAsync([this, snap, done]
    {
      *snap = buildRemoteStateSnapshot();
      done->signal();
    });
    done->wait(2000);
    return *snap;
  });

  remoteApi.setCatalogProvider([this](int offset, int limit) -> cuedeck::remote::RemoteCatalogPage
  {
    if (juce::MessageManager::getInstance()->isThisTheMessageThread())
      return buildRemoteCatalogPage(offset, limit);

    auto page = std::make_shared<cuedeck::remote::RemoteCatalogPage>();
    auto done = std::make_shared<juce::WaitableEvent>();
    juce::MessageManager::callAsync([this, offset, limit, page, done]
    {
      *page = buildRemoteCatalogPage(offset, limit);
      done->signal();
    });
    done->wait(2000);
    return *page;
  });

  remoteApi.setProductionProvider([this]() -> cuedeck::remote::RemoteProductionSnapshot
  {
    if (juce::MessageManager::getInstance()->isThisTheMessageThread())
      return buildRemoteProductionSnapshot();

    auto snap = std::make_shared<cuedeck::remote::RemoteProductionSnapshot>();
    auto done = std::make_shared<juce::WaitableEvent>();
    juce::MessageManager::callAsync([this, snap, done]
    {
      *snap = buildRemoteProductionSnapshot();
      done->signal();
    });
    done->wait(2000);
    return *snap;
  });

  remoteApi.setCommandHandler([this](const juce::String& command, const juce::var& payload) -> juce::String
  {
    if (juce::MessageManager::getInstance()->isThisTheMessageThread())
      return handleRemoteCommand(command, payload);

    auto error = std::make_shared<juce::String>();
    auto done = std::make_shared<juce::WaitableEvent>();
    juce::MessageManager::callAsync([this, command, payload, error, done]
    {
      *error = handleRemoteCommand(command, payload);
      done->signal();
    });
    if (! done->wait(2000))
      return cuedeck::u8s(u8"Timeout ao despachar comando na message thread.");
    return *error;
  });

  remoteServer.setRequestHandler([this](const cuedeck::remote::HttpRequest& request)
  {
    return remoteApi.handle(request);
  });
  remoteServer.setDeniedPageFactory([this]
  {
    return remoteApi.makeDeniedPage();
  });
}

cuedeck::remote::RemoteStateSnapshot AppSession::buildRemoteStateSnapshot() const
{
  cuedeck::remote::RemoteStateSnapshot snap;
  snap.sessionId = remoteSessionId;
  snap.projectRevision = remoteProjectRevision;
  snap.standbyRevision = remoteStandbyRevision;
  snap.catalogRevision = remoteCatalogRevision;
  snap.mode = sessionMode == SessionMode::Espetaculo ? "espetaculo" : "ensaio";
  snap.activeVoices = audioEngine.activeVoiceCount();
  snap.activeClients = remoteServer.activeClientCount();
  snap.panicked = audioEngine.isPanicked();
  snap.generalPause = remoteGeneralPauseActive;
  snap.status = statusMessage;

  const auto& project = projectStore.getProject();
  snap.projectName = project.name;

  snap.standby.index = scheduler.standbyIndex();
  if (const auto* cue = scheduler.standbyCue())
  {
    snap.standby.id = cue->id;
    snap.standby.number = cue->number;
    snap.standby.name = cue->name;
    snap.standby.transition = cue->transition;
    snap.standby.eligible = cue->enabled;
    if (cue->durationSec > 0.0)
      snap.standby.durationSec = cue->durationSec;
  }
  if (snap.standby.id != lastRemoteStandbyId)
  {
    lastRemoteStandbyId = snap.standby.id;
    // Revisão local mutável: o snapshot reflecte o valor actualizado.
    const_cast<AppSession*>(this)->remoteStandbyRevision += 1;
    snap.standbyRevision = remoteStandbyRevision;
  }

  for (const auto& bus : project.buses)
  {
    auto obj = new juce::DynamicObject();
    obj->setProperty("id", bus.id);
    obj->setProperty("name", bus.name);
    obj->setProperty("gainDb", audioEngine.getBusGainDb(bus.id));
    obj->setProperty("muted", bus.muted);
    snap.buses.add(juce::var(obj));
  }

  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    auto obj = new juce::DynamicObject();
    const auto id = cuedeck::persistence::deviceSlotId(i);
    obj->setProperty("id", id);
    juce::String deviceName = audioEngine.getSlotDeviceName(i);
    bool enabled = false;
    if (juce::isPositiveAndBelow(i, (int) project.deviceSlots.size()))
    {
      enabled = project.deviceSlots[(size_t) i].enabled;
      if (deviceName.isEmpty())
        deviceName = project.deviceSlots[(size_t) i].deviceName;
    }
    obj->setProperty("deviceName", deviceName);
    obj->setProperty("enabled", enabled);
    obj->setProperty("open", audioEngine.isSlotOpen(i));
    obj->setProperty("master", i == audioEngine.masterSlotIndex());
    snap.slots.add(juce::var(obj));
  }

  // Compat: primeiras 40 cues no estado rápido; catálogo completo em api/cues.
  const int cueLimit = juce::jmin(40, (int) project.cues.size());
  for (int i = 0; i < cueLimit; ++i)
  {
    const auto& cue = project.cues[(size_t) i];
    auto obj = new juce::DynamicObject();
    obj->setProperty("id", cue.id);
    obj->setProperty("number", cue.number);
    obj->setProperty("name", cue.name);
    if (cue.durationSec > 0.0)
      obj->setProperty("durationSec", cue.durationSec);
    obj->setProperty("transition", cue.transition);
    obj->setProperty("eligible", cue.enabled);
    snap.cues.add(juce::var(obj));
  }

  for (const auto& voice : audioEngine.getVoiceSnapshots())
  {
    cuedeck::remote::RemoteVoiceState v;
    v.instanceId = voice.instanceId;
    v.cueId = voice.cueId;
    v.label = voice.label;
    v.elapsedSec = voice.positionSec;
    v.durationSec = voice.lengthSec;
    v.remainingSec = juce::jmax(0.0, voice.lengthSec - voice.positionSec);
    v.progress = voice.progress;
    v.playing = voice.playing;
    v.paused = voice.paused;
    v.loop = voice.loop;
    snap.voices.push_back(std::move(v));
  }
  snap.showStopwatch = remoteShowStopwatch;
  for (const auto& pad : padBank.padsForCurrentPage())
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("number", pad.number);
    o->setProperty("name", pad.name);
    o->setProperty("hasMedia", pad.mediaPath.isNotEmpty());
    o->setProperty("mode", cuedeck::cues::padModeToString(pad.mode));
    o->setProperty("loop", pad.loop);
    o->setProperty("gainDb", pad.gainDb);
    o->setProperty("colourHex", pad.colourHex);
    bool playing = false;
    const auto voiceId = "pad:" + juce::String(pad.number);
    for (const auto& voice : audioEngine.getVoiceSnapshots())
    {
      if (voice.cueId == voiceId && voice.playing)
      {
        playing = true;
        break;
      }
    }
    o->setProperty("playing", playing);
    snap.pads.add(juce::var(o));
  }
  return snap;
}

cuedeck::remote::RemoteCatalogPage AppSession::buildRemoteCatalogPage(int offset, int limit) const
{
  cuedeck::remote::RemoteCatalogPage page;
  page.catalogRevision = remoteCatalogRevision;
  const auto& project = projectStore.getProject();
  page.total = (int) project.cues.size();
  page.offset = juce::jlimit(0, page.total, offset);
  page.limit = juce::jlimit(1, 500, limit);
  const int end = juce::jmin(page.total, page.offset + page.limit);
  for (int i = page.offset; i < end; ++i)
  {
    const auto& cue = project.cues[(size_t) i];
    auto obj = new juce::DynamicObject();
    obj->setProperty("id", cue.id);
    obj->setProperty("number", cue.number);
    obj->setProperty("name", cue.name);
    if (cue.durationSec > 0.0)
      obj->setProperty("durationSec", cue.durationSec);
    obj->setProperty("transition", cue.transition);
    obj->setProperty("eligible", cue.enabled);
    page.cues.add(juce::var(obj));
  }
  return page;
}

namespace
{
juce::String productionCueTypeLabel(const juce::String& type)
{
  const auto t = type.trim();
  if (t.isEmpty() || t.equalsIgnoreCase("Audio") || t.equalsIgnoreCase(cuedeck::u8s(u8"Áudio")))
    return cuedeck::u8s(u8"Áudio");
  if (t.equalsIgnoreCase("Wait")) return cuedeck::u8s(u8"Espera");
  if (t.equalsIgnoreCase("Group")) return cuedeck::u8s(u8"Grupo");
  if (t.equalsIgnoreCase("Playlist")) return "Playlist";
  if (t.equalsIgnoreCase("Fade")) return "Fade";
  if (t.equalsIgnoreCase("Stop")) return cuedeck::u8s(u8"Parar tudo");
  if (t.equalsIgnoreCase("Pause")) return cuedeck::u8s(u8"Pausar tudo");
  if (t.equalsIgnoreCase("Resume")) return cuedeck::u8s(u8"Retomar tudo");
  if (t.equalsIgnoreCase("Snapshot") || t.equalsIgnoreCase("Recall")) return "Snapshot";
  if (t.equalsIgnoreCase("MidiSend")) return "MIDI";
  if (t.equalsIgnoreCase("Timecode")) return "TC";
  if (t.equalsIgnoreCase("Marker") || t.equalsIgnoreCase("Note")) return cuedeck::u8s(u8"Marcador");
  if (t.equalsIgnoreCase("OscSend")) return "OSC";
  return t;
}

bool isManualEntryTransition(const juce::String& key)
{
  const auto t = key.trim();
  return t.isEmpty() || t.equalsIgnoreCase("Manual") || t.equalsIgnoreCase("GO");
}

bool isAutoFollowEntry(const juce::String& key)
{
  return key.equalsIgnoreCase("AutoFollow")
      || key.equalsIgnoreCase("Auto-Follow")
      || key.equalsIgnoreCase("Follow");
}
}

cuedeck::remote::RemoteProductionSnapshot AppSession::buildRemoteProductionSnapshot() const
{
  cuedeck::remote::RemoteProductionSnapshot snap;
  snap.sessionId = remoteSessionId;
  snap.projectRevision = remoteProjectRevision;
  snap.catalogRevision = remoteCatalogRevision;
  snap.mode = sessionMode == SessionMode::Espetaculo ? "espetaculo" : "ensaio";
  snap.panicked = audioEngine.isPanicked();
  snap.generalPause = remoteGeneralPauseActive;
  snap.status = statusMessage;
  snap.showStopwatch = remoteShowStopwatch;
  snap.showStopwatchActive = remoteShowStopwatch.isNotEmpty();
  snap.pageMessage = appPreferences.productionPageMessage;
  snap.endingWarnMessage = appPreferences.effectiveProductionEndingWarnText();
  snap.prefsRevision = remoteProductionPrefsRevision;

  const auto& project = projectStore.getProject();
  snap.projectName = project.name;
  snap.totalCues = (int) project.cues.size();

  const auto findCue = [&](const juce::String& id) -> const cuedeck::persistence::CueDefinition*
  {
    if (id.isEmpty())
      return nullptr;
    for (const auto& cue : project.cues)
      if (cue.id == id)
        return &cue;
    return nullptr;
  };

  // Cue actual: primeira voz activa; senão a cue seleccionada (foco).
  const auto voices = audioEngine.getVoiceSnapshots();
  const cuedeck::audio::VoiceSnapshot* primaryVoice = nullptr;
  for (const auto& voice : voices)
  {
    if (voice.playing || voice.paused)
    {
      primaryVoice = &voice;
      break;
    }
  }
  if (primaryVoice == nullptr && ! voices.empty())
    primaryVoice = &voices.front();

  if (primaryVoice != nullptr)
  {
    snap.current.present = true;
    snap.current.id = primaryVoice->cueId;
    snap.current.elapsedSec = primaryVoice->positionSec;
    snap.current.durationSec = primaryVoice->lengthSec;
    snap.current.remainingSec = juce::jmax(0.0, primaryVoice->lengthSec - primaryVoice->positionSec);
    snap.current.playing = primaryVoice->playing;
    snap.current.paused = primaryVoice->paused;
    if (const auto* cue = findCue(primaryVoice->cueId))
    {
      snap.current.number = cue->number;
      snap.current.name = cue->name;
      snap.current.type = productionCueTypeLabel(cue->type);
      if (snap.current.durationSec < 0.0 && cue->durationSec > 0.0)
        snap.current.durationSec = cue->durationSec;
    }
    else
    {
      snap.current.name = primaryVoice->label;
    }
  }
  else if (const auto* selected = scheduler.selectedCue())
  {
    snap.current.present = true;
    snap.current.id = selected->id;
    snap.current.number = selected->number;
    snap.current.name = selected->name;
    snap.current.type = productionCueTypeLabel(selected->type);
    if (selected->durationSec > 0.0)
      snap.current.durationSec = selected->durationSec;
  }

  if (const auto* nextCue = scheduler.standbyCue())
  {
    snap.next.present = true;
    snap.next.id = nextCue->id;
    snap.next.number = nextCue->number;
    snap.next.name = nextCue->name;
    snap.next.type = productionCueTypeLabel(nextCue->type);
    snap.next.transition = nextCue->transition.isNotEmpty() ? nextCue->transition : "Manual";
    if (nextCue->durationSec > 0.0)
      snap.next.durationSec = nextCue->durationSec;

    if (isManualEntryTransition(nextCue->transition))
    {
      snap.next.startsMode = "manual";
    }
    else
    {
      // Contagem: wait TIME armado para esta cue, ou restante da voz actual (Follow).
      double eta = -1.0;
      for (const auto& wait : audioEngine.getActiveWaits())
      {
        if (wait.cueId == nextCue->id)
        {
          eta = wait.remainingSec;
          break;
        }
      }
      if (eta < 0.0 && ! audioEngine.getActiveWaits().empty())
        eta = audioEngine.getActiveWaits().front().remainingSec;

      if (eta < 0.0 && isAutoFollowEntry(nextCue->transition) && snap.current.present
          && snap.current.playing && ! snap.current.paused && snap.current.remainingSec >= 0.0)
        eta = snap.current.remainingSec;

      if (eta >= 0.0)
      {
        snap.next.startsMode = "countdown";
        snap.next.startsInSec = eta;
      }
      else if (nextCue->transition.equalsIgnoreCase("AutoContinue")
               || nextCue->transition.equalsIgnoreCase("Continue")
               || nextCue->transition.equalsIgnoreCase("Auto-Continue"))
      {
        // Continue dispara no mesmo GO — sem contagem isolada.
        snap.next.startsMode = "manual";
      }
      else
      {
        snap.next.startsMode = "unknown";
      }
    }
  }

  for (const auto& cue : project.cues)
  {
    auto obj = new juce::DynamicObject();
    obj->setProperty("id", cue.id);
    obj->setProperty("number", cue.number);
    obj->setProperty("name", cue.name);
    obj->setProperty("type", productionCueTypeLabel(cue.type));
    if (cue.durationSec > 0.0)
      obj->setProperty("durationSec", cue.durationSec);
    obj->setProperty("transition", cue.transition.isNotEmpty() ? cue.transition : "Manual");
    obj->setProperty("eligible", cue.enabled);
    snap.cues.add(juce::var(obj));
  }
  return snap;
}

juce::String AppSession::handleRemoteCommand(const juce::String& command, const juce::var& payload)
{
  using cuedeck::control::Command;

  const auto expectedStandbyId = payload.getProperty("expectedStandbyId", {}).toString();
  if (command == "go" && expectedStandbyId.isNotEmpty())
  {
    const auto* standby = scheduler.standbyCue();
    if (standby == nullptr || standby->id != expectedStandbyId)
      return cuedeck::u8s(u8"Standby desactualizado — actualiza o estado antes de GO.");
  }
  if (payload.hasProperty("expectedStandbyRevision"))
  {
    const auto expectedRev = (juce::int64) (int) payload.getProperty("expectedStandbyRevision", 0);
    if (expectedRev > 0 && expectedRev != remoteStandbyRevision
        && (command == "go" || command == "prepare_cue"))
      return cuedeck::u8s(u8"Revisão de standby desactualizada.");
  }

  if (command == "go")
  {
    commands.dispatch(Command::Go);
    return {};
  }
  if (command == "stop")
  {
    remoteGeneralPauseActive = false;
    remoteGeneralPauseCueIds.clear();
    commands.dispatch(Command::StopAll);
    return {};
  }
  if (command == "pause")
  {
    // Pausa selectiva: só vozes a tocar; não reativa pausas manuais anteriores.
    remoteGeneralPauseCueIds = audioEngine.pauseAllCapturingIds();
    remoteGeneralPauseActive = ! remoteGeneralPauseCueIds.empty();
    return {};
  }
  if (command == "resume")
  {
    if (remoteGeneralPauseActive)
    {
      audioEngine.resumeCueIds(remoteGeneralPauseCueIds);
      remoteGeneralPauseCueIds.clear();
      remoteGeneralPauseActive = false;
    }
    return {};
  }
  if (command == "panic")
  {
    remoteGeneralPauseActive = false;
    remoteGeneralPauseCueIds.clear();
    commands.dispatch(Command::Panic);
    return {};
  }
  if (command == "select_cue")
  {
    const auto cueId = payload.getProperty("cueId", {}).toString();
    if (cueId.isEmpty())
      return cuedeck::u8s(u8"cueId em falta.");
    commands.selectCue(cueId);
    return {};
  }
  if (command == "prepare_cue")
  {
    const auto cueId = payload.getProperty("cueId", {}).toString();
    if (cueId.isEmpty())
      return cuedeck::u8s(u8"cueId em falta.");
    if (! scheduler.armStandbyById(cueId))
      return cuedeck::u8s(u8"Cue inexistente.");
    ++remoteStandbyRevision;
    return {};
  }
  if (command == "set_gain")
  {
    const auto busId = payload.getProperty("busId", {}).toString();
    if (busId.isEmpty())
      return cuedeck::u8s(u8"busId em falta.");
    const double gainDb = (double) payload.getProperty("gainDb", 0.0);
    if (! std::isfinite(gainDb)
        || gainDb < cuedeck::remote::RemoteControlApi::kGainMinDb
        || gainDb > cuedeck::remote::RemoteControlApi::kGainMaxDb)
      return cuedeck::u8s(u8"Ganho inválido.");
    audioEngine.setBusGainDb(busId, gainDb);
    for (auto& bus : projectStore.getProjectMutable().buses)
    {
      if (bus.id == busId)
      {
        bus.gainDb = gainDb;
        break;
      }
    }
    projectStore.markDirty();
    bumpRemoteProjectRevision();
    return {};
  }
  if (command == "trigger_pad")
  {
    const int padNumber = (int) payload.getProperty("padNumber", 0);
    juce::String err;
    if (! triggerPad(padNumber, err))
      return err.isNotEmpty() ? err : cuedeck::u8s(u8"Falha ao disparar pad.");
    return {};
  }
  if (command == "release_pad")
  {
    const int padNumber = (int) payload.getProperty("padNumber", 0);
    releasePad(padNumber);
    return {};
  }
  return cuedeck::u8s(u8"Comando desconhecido: ") + command;
}

bool AppSession::startRemoteControl(const juce::String& bindAddress, juce::String& error)
{
  auto address = bindAddress.trim();
  if (address.isEmpty())
    address = remoteBindAddressPreference.isNotEmpty()
                ? remoteBindAddressPreference
                : cuedeck::remote::RemoteHttpServer::defaultBindAddress();
  remoteBindAddressPreference = address;

  if (remoteApi.accessToken().isEmpty())
    remoteApi.setAccessToken(cuedeck::remote::RemoteControlApi::generateAccessToken());
  ensureRemoteSessionId();

  wireRemoteControlHandlers();
  if (! remoteServer.start(kRemoteControlPort, address, error))
  {
    statusMessage = error;
    return false;
  }
  remoteQrUrlCache.clear();
  remoteQrCache = {};
  productionQrUrlCache.clear();
  productionQrCache = {};
  statusMessage = cuedeck::u8s(u8"Controlo remoto activo em ") + remoteControlUrl()
                  + cuedeck::u8s(u8" (link com token secreto). Produção: ")
                  + productionViewUrl();
  return true;
}

void AppSession::stopRemoteControl()
{
  remoteServer.stop();
  remoteQrUrlCache.clear();
  remoteQrCache = {};
  productionQrUrlCache.clear();
  productionQrCache = {};
  if (statusMessage.containsIgnoreCase("Controlo remoto activo"))
    statusMessage = cuedeck::u8s(u8"Controlo remoto parado.");
}

bool AppSession::setRemoteControlBindAddress(const juce::String& bindAddress, juce::String& error)
{
  remoteBindAddressPreference = bindAddress.trim().isNotEmpty()
                                  ? bindAddress.trim()
                                  : cuedeck::remote::RemoteHttpServer::defaultBindAddress();
  if (! isRemoteControlRunning())
    return true;
  return startRemoteControl(remoteBindAddressPreference, error);
}

bool AppSession::isRemoteControlRunning() const noexcept
{
  return remoteServer.isRunning();
}

juce::String AppSession::remoteControlBindAddress() const
{
  if (remoteServer.isRunning() && remoteServer.bindHost().isNotEmpty())
    return remoteServer.bindHost();
  if (remoteBindAddressPreference.isNotEmpty())
    return remoteBindAddressPreference;
  return cuedeck::remote::RemoteHttpServer::defaultBindAddress();
}

juce::StringArray AppSession::remoteControlNetworkAddresses() const
{
  return cuedeck::remote::RemoteHttpServer::listNetworkAddresses();
}

int AppSession::remoteControlPort() const noexcept
{
  return remoteServer.isRunning() ? remoteServer.boundPort() : kRemoteControlPort;
}

juce::String AppSession::remoteControlUrl() const
{
  if (! remoteServer.isRunning())
    return {};
  const auto base = remoteServer.publicUrl();
  const auto path = cuedeck::remote::RemoteControlApi::publicPathForToken(remoteApi.accessToken());
  if (base.isEmpty() || path.isEmpty())
    return {};
  return base + path;
}

juce::String AppSession::productionViewUrl() const
{
  if (! remoteServer.isRunning())
    return {};
  const auto base = remoteServer.publicUrl();
  if (base.isEmpty())
    return {};
  return base + cuedeck::remote::RemoteControlApi::publicProductionPath();
}

void AppSession::bumpProductionPrefsRevision() noexcept
{
  ++remoteProductionPrefsRevision;
}

juce::String AppSession::remoteControlStatusText() const
{
  if (! remoteServer.isRunning())
    return cuedeck::u8s(u8"Servidor parado (não escuta).");

  juce::String text = cuedeck::u8s(u8"A escutar em ") + remoteServer.bindHost()
                      + ":" + juce::String(remoteServer.boundPort());
  if (remoteServer.isLoopbackOnly())
    text += cuedeck::u8s(u8" · só este PC");
  else
    text += cuedeck::u8s(u8" · rede local");
  text += cuedeck::u8s(u8" · ") + juce::String(remoteServer.activeClientCount())
          + cuedeck::u8s(u8" cliente(s) · acesso por token no URL");
  return text;
}

juce::Image AppSession::remoteControlQrImage() const
{
  const auto url = remoteControlUrl();
  if (url.isEmpty())
  {
    remoteQrUrlCache.clear();
    remoteQrCache = {};
    return {};
  }
  if (url == remoteQrUrlCache && remoteQrCache.isValid())
    return remoteQrCache;
  remoteQrUrlCache = url;
  remoteQrCache = cuedeck::remote::encodeImage(url, 5, 2);
  return remoteQrCache;
}

juce::Image AppSession::productionViewQrImage() const
{
  const auto url = productionViewUrl();
  if (url.isEmpty())
  {
    productionQrUrlCache.clear();
    productionQrCache = {};
    return {};
  }
  if (url == productionQrUrlCache && productionQrCache.isValid())
    return productionQrCache;
  productionQrUrlCache = url;
  productionQrCache = cuedeck::remote::encodeImage(url, 5, 2);
  return productionQrCache;
}

int AppSession::remoteControlActiveClientCount() const
{
  return remoteServer.activeClientCount();
}

std::vector<cuedeck::remote::RemoteClientInfo> AppSession::remoteControlClients() const
{
  return remoteServer.listClients();
}

void AppSession::blockRemoteClient(const juce::String& ip)
{
  remoteServer.blockClient(ip);
  statusMessage = cuedeck::u8s(u8"Cliente remoto bloqueado: ") + ip;
}

void AppSession::unblockRemoteClient(const juce::String& ip)
{
  remoteServer.unblockClient(ip);
  statusMessage = cuedeck::u8s(u8"Cliente remoto desbloqueado: ") + ip;
}

juce::String AppSession::remoteControlAccessToken() const
{
  return remoteApi.accessToken();
}

void AppSession::regenerateRemoteControlAccessToken()
{
  remoteApi.setAccessToken(cuedeck::remote::RemoteControlApi::generateAccessToken());
  remoteSessionId = cuedeck::remote::RemoteControlApi::generateAccessToken();
  remoteGeneralPauseActive = false;
  remoteGeneralPauseCueIds.clear();
  remoteQrUrlCache.clear();
  remoteQrCache = {};
  if (isRemoteControlRunning())
    statusMessage = cuedeck::u8s(u8"Novo link secreto gerado. O QR anterior deixou de funcionar.");
}

}

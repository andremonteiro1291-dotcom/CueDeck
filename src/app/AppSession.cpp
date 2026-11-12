#include "app/AppSession.h"
#include "app/Utf8.h"

namespace cuedeck::app
{
AppSession::AppSession() = default;
AppSession::~AppSession() { shutdown(); }

void AppSession::initialise()
{
  mediaRoot = juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo");
  demoWav = mediaRoot.getChildFile("sine_440.wav");
  demoProject = juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("cuedeck_demo_project.json");

  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  projectStore.setProject(project);
  projectStore.clearDirty();
  scheduler.setCues(project.cues);
  padBank.setPads(cuedeck::cues::PadBank::makeDemoPads());
  editDocument = cuedeck::media::EditDocument::makeDemo();
  mediaLibrary.scanDemoFolder(mediaRoot);

  audioEngine.prepare(project.sampleRate, project.bufferSize);
  audioEngine.setBuses(project.buses);
  commands.bind(scheduler, audioEngine, projectStore);
  tcClock.setRunning(true);
  statusMessage = "Projecto demo carregado com biblioteca de media.";
}

void AppSession::shutdown()
{
  audioEngine.shutdown();
}

void AppSession::setMode(SessionMode next) noexcept
{
  sessionMode = next;
}

void AppSession::tick(double deltaSec)
{
  if (! tcClock.isRunning())
    tcClock.setRunning(true);
  tcClock.tick(deltaSec);
}

juce::File AppSession::resolveMedia(const juce::String& relativeOrAbsolute) const
{
  return cuedeck::media::MediaLibrary::resolvePath(relativeOrAbsolute);
}

bool AppSession::saveProject(juce::String& error)
{
  if (! projectStore.saveToFile(demoProject, error))
    return false;
  statusMessage = "Projecto guardado.";
  return true;
}

bool AppSession::loadProject(juce::String& error)
{
  if (! projectStore.loadFromFile(demoProject, error))
    return false;

  audioEngine.stopAllImmediate();
  scheduler.setCues(projectStore.getProject().cues);
  audioEngine.setBuses(projectStore.getProject().buses);
  statusMessage = "Projecto reaberto (sem autoplay).";
  return true;
}

bool AppSession::playMediaRelative(const juce::String& relativePath,
                                   const juce::String& busId,
                                   const juce::String& voiceLabel,
                                   juce::String& error,
                                   double gainDb)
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

  const bool ok = audioEngine.playFile(path, busId, voiceLabel, gainDb, error);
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
  if (! cuedeck::media::MediaImporter::importFile(source, destDir, storedPath, error))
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
  if (! audioEngine.applyDeviceSetup(sampleRate, bufferSize, deviceName, error))
  {
    statusMessage = error;
    return false;
  }

  projectStore.getProjectMutable().sampleRate = sampleRate;
  projectStore.getProjectMutable().bufferSize = bufferSize;
  projectStore.markDirty();
  audioEngine.setBuses(projectStore.getProject().buses);
  statusMessage = cuedeck::u8s(u8"Áudio aplicado: ") + juce::String(sampleRate) + " Hz, buffer "
                  + juce::String(bufferSize);
  return true;
}
}

#include "app/AppSession.h"

namespace cuedeck::app
{
AppSession::AppSession() = default;
AppSession::~AppSession() { shutdown(); }

void AppSession::initialise()
{
  demoWav = juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo/sine_440.wav");
  demoProject = juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("cuedeck_demo_project.json");

  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  projectStore.setProject(project);
  projectStore.clearDirty();
  scheduler.setCues(project.cues);
  padBank.setPads(cuedeck::cues::PadBank::makeDemoPads());
  audioEngine.prepare(project.sampleRate, project.bufferSize);
  audioEngine.setBuses(project.buses);
  commands.bind(scheduler, audioEngine, projectStore);
}

void AppSession::shutdown()
{
  audioEngine.shutdown();
}

bool AppSession::saveProject(juce::String& error)
{
  return projectStore.saveToFile(demoProject, error);
}

bool AppSession::loadProject(juce::String& error)
{
  if (! projectStore.loadFromFile(demoProject, error))
    return false;

  audioEngine.stopAllImmediate();
  scheduler.setCues(projectStore.getProject().cues);
  audioEngine.setBuses(projectStore.getProject().buses);
  return true;
}

bool AppSession::playMediaRelative(const juce::String& relativePath,
                                   const juce::String& busId,
                                   const juce::String& voiceLabel,
                                   juce::String& error)
{
  if (audioEngine.isPanicked())
    audioEngine.clearPanic();

  auto path = juce::File(CUEDECK_SOURCE_DIR).getChildFile(relativePath);
  if (! path.existsAsFile())
    path = demoWav;

  return audioEngine.playFile(path, busId, voiceLabel, error);
}
}

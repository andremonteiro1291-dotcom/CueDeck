#pragma once

#include "app/AppView.h"
#include "audio/AudioEngine.h"
#include "control/CommandDispatcher.h"
#include "cues/CueScheduler.h"
#include "cues/PadBank.h"
#include "persistence/ProjectStore.h"
#include "plugins/PluginHostController.h"

namespace cuedeck::app
{
/** Estado partilhado da aplicação — UI só observa e despacha comandos. */
class AppSession
{
public:
  AppSession();
  ~AppSession();

  void initialise();
  void shutdown();

  cuedeck::persistence::ProjectStore& store() noexcept { return projectStore; }
  const cuedeck::persistence::ProjectStore& store() const noexcept { return projectStore; }
  cuedeck::audio::AudioEngine& engine() noexcept { return audioEngine; }
  cuedeck::cues::CueScheduler& cues() noexcept { return scheduler; }
  cuedeck::cues::PadBank& pads() noexcept { return padBank; }
  cuedeck::control::CommandDispatcher& dispatcher() noexcept { return commands; }
  cuedeck::plugins::PluginHostController& plugins() noexcept { return pluginHost; }

  AppView currentView() const noexcept { return view; }
  void setView(AppView v) noexcept { view = v; }

  juce::File demoWavPath() const { return demoWav; }
  juce::File demoProjectPath() const { return demoProject; }

  bool saveProject(juce::String& error);
  bool loadProject(juce::String& error);
  bool playMediaRelative(const juce::String& relativePath,
                         const juce::String& busId,
                         const juce::String& voiceLabel,
                         juce::String& error);

private:
  cuedeck::persistence::ProjectStore projectStore;
  cuedeck::audio::AudioEngine audioEngine;
  cuedeck::cues::CueScheduler scheduler;
  cuedeck::cues::PadBank padBank;
  cuedeck::control::CommandDispatcher commands;
  cuedeck::plugins::PluginHostController pluginHost;

  AppView view { AppView::Cues };
  juce::File demoWav;
  juce::File demoProject;
};
}

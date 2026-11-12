#include "MainComponent.h"

#include "control/CommandDispatcher.h"
#include "ui/LookAndFeelTokens.h"

#include <cmath>

namespace cuedeck::ui
{
MainComponent::MainComponent()
{
  session.initialise();

  addAndMakeVisible(topBar);
  addAndMakeVisible(sideNav);
  addAndMakeVisible(transportBar);
  addAndMakeVisible(cuesView);
  addAndMakeVisible(cueInspector);
  addChildComponent(padsView);
  addChildComponent(timelineView);
  addChildComponent(mixerView);
  addChildComponent(routingView);
  addChildComponent(settingsView);

  saveButton.setColour(juce::TextButton::buttonColourId, tokens::surface);
  saveButton.setColour(juce::TextButton::textColourOffId, tokens::text);
  loadButton.setColour(juce::TextButton::buttonColourId, tokens::surface);
  loadButton.setColour(juce::TextButton::textColourOffId, tokens::text);
  pluginButton.setColour(juce::TextButton::buttonColourId, tokens::surface);
  pluginButton.setColour(juce::TextButton::textColourOffId, tokens::text);
  addAndMakeVisible(saveButton);
  addAndMakeVisible(loadButton);
  addAndMakeVisible(pluginButton);

  wireCallbacks();
  showView(cuedeck::app::AppView::Cues);
  setSize(1440, 900);
  startTimerHz(15);
  refreshAll();
}

MainComponent::~MainComponent()
{
  stopTimer();
  session.shutdown();
}

void MainComponent::wireCallbacks()
{
  sideNav.onViewChanged = [this](cuedeck::app::AppView v) { showView(v); };

  transportBar.onGo = [this] { onGo(); };
  transportBar.onPause = [this] { onPause(); };
  transportBar.onStop = [this] { onStop(); };
  transportBar.onPanic = [this] { onPanic(); };

  saveButton.onClick = [this] { onSave(); };
  loadButton.onClick = [this] { onLoad(); };
  pluginButton.onClick = [this] { onOpenPlugin(); };

  cuesView.onCueSelected = [this](int row)
  {
    session.cues().selectByIndex(row);
    refreshAll();
  };

  cueInspector.onGainFadeChanged = [this](const juce::String& cueId, double gain, double fade)
  {
    session.store().updateSelectedCueGainFade(cueId, gain, fade);
    refreshAll();
  };

  padsView.onPadTriggered = [this](const cuedeck::cues::PadDefinition& pad)
  {
    juce::String error;
    session.playMediaRelative(pad.mediaPath, pad.busId, pad.name, error);
    lastHighlightedPad = pad.number;
    refreshAll();
  };

  padsView.onPageChanged = [this](int page)
  {
    session.pads().setPage(page);
    refreshAll();
  };

  mixerView.onGain = [this](const juce::String& busId, double db)
  {
    session.engine().setBusGainDb(busId, db);
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == busId) { b.gainDb = db; break; }
    session.store().markDirty();
  };

  mixerView.onMute = [this](const juce::String& busId, bool muted)
  {
    session.engine().setBusMuted(busId, muted);
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == busId) { b.muted = muted; break; }
    session.store().markDirty();
  };

  mixerView.onSolo = [this](const juce::String& busId, bool solo)
  {
    session.engine().setBusSolo(busId, solo);
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == busId) { b.solo = solo; break; }
    session.store().markDirty();
  };

  settingsView.onApply = [this](int /*sr*/, int /*buf*/)
  {
    // Aplicar device/buffer real fica para M2; regista intenção no projecto.
    session.store().getProjectMutable().sampleRate = settingsView.getDraftSampleRate();
    session.store().getProjectMutable().bufferSize = settingsView.getDraftBufferSize();
    session.store().markDirty();
    refreshAll();
  };

  settingsView.onCancel = [this] { refreshAll(); };
}

void MainComponent::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
}

void MainComponent::resized()
{
  auto area = getLocalBounds();
  topBar.setBounds(area.removeFromTop(56));
  transportBar.setBounds(area.removeFromBottom(88));

  auto utility = area.removeFromBottom(36).reduced(12, 4);
  saveButton.setBounds(utility.removeFromLeft(100));
  utility.removeFromLeft(6);
  loadButton.setBounds(utility.removeFromLeft(100));
  utility.removeFromLeft(6);
  pluginButton.setBounds(utility.removeFromLeft(130));

  sideNav.setBounds(area.removeFromLeft(112));

  if (session.currentView() == cuedeck::app::AppView::Cues)
  {
    cueInspector.setBounds(area.removeFromRight(300));
    cuesView.setBounds(area);
  }
  else if (activeCentre != nullptr)
  {
    cueInspector.setVisible(false);
    activeCentre->setBounds(area);
  }
}

void MainComponent::showView(cuedeck::app::AppView view)
{
  session.setView(view);
  sideNav.setCurrentView(view);

  cuesView.setVisible(view == cuedeck::app::AppView::Cues);
  cueInspector.setVisible(view == cuedeck::app::AppView::Cues);
  padsView.setVisible(view == cuedeck::app::AppView::Pads);
  timelineView.setVisible(view == cuedeck::app::AppView::Timeline);
  mixerView.setVisible(view == cuedeck::app::AppView::Mixer);
  routingView.setVisible(view == cuedeck::app::AppView::Routing);
  settingsView.setVisible(view == cuedeck::app::AppView::Settings);

  switch (view)
  {
    case cuedeck::app::AppView::Cues: activeCentre = &cuesView; break;
    case cuedeck::app::AppView::Pads: activeCentre = &padsView; break;
    case cuedeck::app::AppView::Timeline: activeCentre = &timelineView; break;
    case cuedeck::app::AppView::Mixer: activeCentre = &mixerView; break;
    case cuedeck::app::AppView::Routing: activeCentre = &routingView; break;
    case cuedeck::app::AppView::Settings: activeCentre = &settingsView; break;
  }

  resized();
  refreshAll();
}

juce::String MainComponent::formatTimecode(double seconds, int fps)
{
  const int totalFrames = (int) std::llround(seconds * (double) fps);
  const int ff = totalFrames % fps;
  int rem = totalFrames / fps;
  const int ss = rem % 60; rem /= 60;
  const int mm = rem % 60;
  const int hh = rem / 60;
  return juce::String::formatted("%02d:%02d:%02d:%02d", hh, mm, ss, ff);
}

void MainComponent::timerCallback()
{
  displayTimecodeSec += 1.0 / 15.0;
  if (session.engine().activeVoiceCount() > 0)
    timelineClockSec += 1.0 / 15.0;
  refreshAll();
}

void MainComponent::refreshAll()
{
  const auto& project = session.store().getProject();
  const auto voices = session.engine().getVoiceSnapshots();
  const auto meters = session.engine().getBusMeters();

  topBar.setProjectName(project.name);
  topBar.setSaved(! session.store().isDirty());
  topBar.setEngineInfo(juce::String(session.engine().sampleRate()) + " Hz · "
                       + juce::String(session.engine().bufferSize()) + " · "
                       + session.engine().deviceStatus());
  topBar.setTimecode(formatTimecode(displayTimecodeSec));

  if (const auto* next = session.cues().selectedCue())
    transportBar.setNextCueText(next->name + " (" + next->number + ")");
  else
    transportBar.setNextCueText("(nenhuma)");

  cuesView.refresh(project.cues, session.cues().selectedIndex(), voices);

  if (const auto* sel = session.cues().selectedCue())
    cueInspector.setCue(sel);
  else
    cueInspector.setCue(nullptr);

  juce::StringArray outs;
  for (const auto& b : project.buses)
    outs.add(b.name);
  cueInspector.setOutputOptions(outs);

  padsView.refresh(session.pads(), voices, lastHighlightedPad);
  timelineView.refresh(timelineClockSec);
  mixerView.refresh(project.buses, meters);
  routingView.refresh(project.buses, project.routing);
  settingsView.refresh(project.sampleRate, project.bufferSize,
                       session.engine().getAvailableDeviceNames());
  settingsView.setSyncLocked(! session.engine().isPanicked());
}

void MainComponent::onGo()
{
  if (session.engine().isPanicked())
    session.engine().clearPanic();
  session.dispatcher().dispatch(cuedeck::control::Command::Go);
  refreshAll();
}

void MainComponent::onPause()
{
  session.dispatcher().dispatch(cuedeck::control::Command::PauseAll);
  refreshAll();
}

void MainComponent::onStop()
{
  session.dispatcher().dispatch(cuedeck::control::Command::StopAll);
  refreshAll();
}

void MainComponent::onPanic()
{
  session.dispatcher().dispatch(cuedeck::control::Command::Panic);
  refreshAll();
}

void MainComponent::onSave()
{
  juce::String error;
  session.saveProject(error);
  refreshAll();
}

void MainComponent::onLoad()
{
  juce::String error;
  session.loadProject(error);
  refreshAll();
}

void MainComponent::onOpenPlugin()
{
  juce::String error, detail;
  if (! session.plugins().tryOpenFirstSystemVst3(detail))
    session.plugins().openDemoEditorWindow(error);
}
}

#include "MainComponent.h"

#include "control/CommandDispatcher.h"
#include "ui/LookAndFeelTokens.h"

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

  auto style = [](juce::TextButton& b)
  {
    b.setColour(juce::TextButton::buttonColourId, tokens::surface);
    b.setColour(juce::TextButton::textColourOffId, tokens::text);
  };
  style(saveButton);
  style(loadButton);
  style(importButton);
  style(pluginButton);
  importButton.setColour(juce::TextButton::buttonColourId, tokens::accent);
  importButton.setColour(juce::TextButton::textColourOffId, tokens::background);

  statusBar.setColour(juce::Label::textColourId, tokens::textSecondary);
  statusBar.setJustificationType(juce::Justification::centredLeft);

  addAndMakeVisible(saveButton);
  addAndMakeVisible(loadButton);
  addAndMakeVisible(importButton);
  addAndMakeVisible(pluginButton);
  addAndMakeVisible(statusBar);

  masterLabel.setText("Volume PA", juce::dontSendNotification);
  masterLabel.setColour(juce::Label::textColourId, tokens::textSecondary);
  masterSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  masterSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
  masterSlider.setRange(-60.0, 12.0, 0.1);
  masterSlider.setValue(0.0);
  masterSlider.setColour(juce::Slider::thumbColourId, tokens::text);
  masterSlider.setColour(juce::Slider::trackColourId, tokens::accent);
  masterSlider.onValueChange = [this]
  {
    const double db = masterSlider.getValue();
    session.engine().setBusGainDb("bus.pa", db);
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == "bus.pa") { b.gainDb = db; break; }
    session.store().markDirty();
  };
  addAndMakeVisible(masterLabel);
  addAndMakeVisible(masterSlider);
  setWantsKeyboardFocus(true);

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
  importButton.onClick = [this] { onImportCueMedia(); };
  pluginButton.onClick = [this] { onOpenPlugin(); };

  cuesView.onCueSelected = [this](int row)
  {
    session.cues().selectByIndex(row);
    refreshAll();
  };

  cueInspector.onNameChanged = [this](const juce::String& cueId, const juce::String& newName)
  {
    if (! session.store().renameCue(cueId, newName))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onGainFadeChanged = [this](const juce::String& cueId, double gain, double fade)
  {
    session.store().updateSelectedCueGainFade(cueId, gain, fade);
    session.engine().setLiveCueGainDb(cueId, gain);
  };
  cueInspector.onFileDropped = [this](const juce::File& file)
  {
    juce::String error;
    session.assignFileToSelectedCue(file, error);
    refreshAll();
    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
  };
  cueInspector.onOutputChanged = [this](const juce::String& cueId, const juce::String& busId)
  {
    session.store().updateCueOutput(cueId, busId);
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
  };

  padsView.onPadTriggered = [this](const cuedeck::cues::PadDefinition& pad)
  {
    juce::String error;
    session.playMediaRelative(pad.mediaPath, pad.busId, pad.name, error, 0.0);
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

  settingsView.onApply = [this](int sr, int buf)
  {
    juce::String error;
    session.applyAudioSettings(sr, buf, settingsView.getSelectedDeviceName(), error);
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

  auto utility = area.removeFromBottom(40).reduced(12, 4);
  saveButton.setBounds(utility.removeFromLeft(100));
  utility.removeFromLeft(6);
  loadButton.setBounds(utility.removeFromLeft(100));
  utility.removeFromLeft(6);
  importButton.setBounds(utility.removeFromLeft(130));
  utility.removeFromLeft(6);
  pluginButton.setBounds(utility.removeFromLeft(130));
  utility.removeFromLeft(12);
  masterLabel.setBounds(utility.removeFromLeft(78));
  masterSlider.setBounds(utility.removeFromLeft(180));
  utility.removeFromLeft(8);
  statusBar.setBounds(utility);

  sideNav.setBounds(area.removeFromLeft(112));

  if (session.currentView() == cuedeck::app::AppView::Cues)
  {
    cueInspector.setVisible(true);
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

void MainComponent::timerCallback()
{
  session.tick(1.0 / 15.0);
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
  topBar.setTimecode(juce::String(session.timecode().getDisplayString()));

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
  settingsView.setSyncLocked(session.timecode().isLocked());
  statusBar.setText(session.lastStatus(), juce::dontSendNotification);
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
  if (key == juce::KeyPress::spaceKey)
  {
    onGo();
    return true;
  }
  if (key == juce::KeyPress::escapeKey)
  {
    onPanic();
    return true;
  }
  return false;
}

void MainComponent::onGo()
{
  if (session.engine().isPanicked())
    session.engine().clearPanic();
  session.dispatcher().dispatch(cuedeck::control::Command::Go);
  const auto err = session.dispatcher().getLastError();
  if (err.isNotEmpty())
    statusBar.setText(err, juce::dontSendNotification);
  refreshAll();
  if (err.isNotEmpty())
    statusBar.setText(err, juce::dontSendNotification);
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
  session.timecode().clearLock();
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

void MainComponent::onImportCueMedia()
{
  juce::String error;
  bool ok = false;
  if (session.currentView() == cuedeck::app::AppView::Pads)
  {
    if (lastHighlightedPad < 1)
    {
      statusBar.setText("Clica num pad e depois em Ficheiro da cue.", juce::dontSendNotification);
      return;
    }
    ok = session.importAudioForPad(lastHighlightedPad, error);
  }
  else
  {
    ok = session.importAudioForSelectedCue(error);
  }

  refreshAll();
  if (! ok && error.isNotEmpty())
    statusBar.setText(error, juce::dontSendNotification);
}

void MainComponent::onOpenPlugin()
{
  juce::String error, detail;
  if (! session.plugins().tryOpenFirstSystemVst3(detail))
    session.plugins().openDemoEditorWindow(error);
}
}

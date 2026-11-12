#include "MainComponent.h"
#include "app/Utf8.h"

#include "control/CommandDispatcher.h"
#include "media/MediaLibrary.h"
#include "ui/LookAndFeelTokens.h"

#include <cmath>

namespace
{
constexpr int kCueLibraryWidth = 240;
constexpr int kCueInspectorWidth = 320;
constexpr int kMixerToggleHeight = 28;
constexpr int kMixerDockHeight = 236;

juce::TextButton* rearmButton(juce::Component& parent)
{
  return dynamic_cast<juce::TextButton*>(parent.findChildWithID("rearm"));
}

/** Uma descida de Space ou Escape. A repetição com a tecla ainda em baixo não conta. */
struct TransportKeyLatch final : public juce::KeyListener
{
  bool spaceHeld = false;
  bool escapeHeld = false;

  bool keyPressed(const juce::KeyPress&, juce::Component*) override
  {
    return false;
  }

  bool keyStateChanged(bool, juce::Component*) override
  {
    if (! juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::spaceKey))
      spaceHeld = false;
    if (! juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::escapeKey))
      escapeHeld = false;
    return false;
  }
};

TransportKeyLatch transportKeyLatch;

bool textEditorHasKeyboardFocus()
{
  const auto* focused = juce::Component::getCurrentlyFocusedComponent();
  return dynamic_cast<const juce::TextEditor*>(focused) != nullptr;
}
}

namespace cuedeck::ui
{
MainComponent::MainComponent()
{
  session.initialise();

  addAndMakeVisible(topBar);
  addAndMakeVisible(sideNav);
  addAndMakeVisible(transportBar);
  addAndMakeVisible(cuesView);
  addAndMakeVisible(cueLibrary);
  addAndMakeVisible(cueInspectorViewport);
  cueInspectorViewport.setViewedComponent(&cueInspector, false);
  cueInspectorViewport.setScrollBarsShown(true, false);
  cueInspectorViewport.setScrollBarThickness(10);
  cueInspectorViewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
  cueInspectorViewport.getVerticalScrollBar().setColour(juce::ScrollBar::backgroundColourId, tokens::panel);
  cueInspectorViewport.getVerticalScrollBar().setColour(juce::ScrollBar::thumbColourId, tokens::textSecondary);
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
  style(saveAsButton);
  style(loadButton);
  style(importButton);
  style(pluginButton);
  saveButton.setTooltip(cuedeck::u8s(u8"Guardar — Ctrl+S"));
  saveAsButton.setTooltip(cuedeck::u8s(u8"Guardar como… (bloqueado em Espetáculo)"));
  loadButton.setTooltip(cuedeck::u8s(u8"Reabrir — Ctrl+O (bloqueado em Espetáculo)"));
  importButton.setTooltip(cuedeck::u8s(u8"Atribuir ficheiro à cue seleccionada (bloqueado em Espetáculo; PathSafety rejeita .. / absolutos)"));
  pluginButton.setTooltip(cuedeck::u8s(u8"Editor VST demo / primeiro VST3 (em processo — sem isolamento OOP; crash do plugin pode derrubar a app)"));
  pluginHostNote.setText(cuedeck::u8s(u8"Sem plugins por bus; host VST sem isolamento OOP neste marco."),
                         juce::dontSendNotification);
  pluginHostNote.setTooltip(cuedeck::u8s(
      u8"Stub — sem plugins por bus; host VST em processo, sem isolamento OOP neste marco."));
  pluginHostNote.setFont(juce::FontOptions(11.0f));
  pluginHostNote.setColour(juce::Label::textColourId, tokens::warning);
  pluginHostNote.setJustificationType(juce::Justification::centredLeft);
  pluginHostNote.setMinimumHorizontalScale(0.55f);
  mixerToggle.setWantsKeyboardFocus(false);
  mixerToggle.setMouseClickGrabsKeyboardFocus(false);
  styleMixerToggle();
  importButton.setColour(juce::TextButton::buttonColourId, tokens::accent);
  importButton.setColour(juce::TextButton::textColourOffId, tokens::background);

  statusBar.setColour(juce::Label::textColourId, tokens::textSecondary);
  statusBar.setJustificationType(juce::Justification::centredLeft);

  addAndMakeVisible(saveButton);
  addAndMakeVisible(saveAsButton);
  addAndMakeVisible(loadButton);
  addAndMakeVisible(importButton);
  addAndMakeVisible(pluginButton);
  addAndMakeVisible(pluginHostNote);
  addAndMakeVisible(mixerToggle);
  addAndMakeVisible(statusBar);

  masterLabel.setText("Volume PA", juce::dontSendNotification);
  masterLabel.setColour(juce::Label::textColourId, tokens::textSecondary);
  masterSlider.setSliderStyle(juce::Slider::LinearHorizontal);
  masterSlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 56, 20);
  masterSlider.setRange(-60.0, 12.0, 0.1);
  masterSlider.setValue(0.0);
  masterSlider.setTooltip(cuedeck::u8s(
      u8"Volume do bus PA (dB). Em Espetáculo altera o motor ao vivo; o JSON sincroniza ao sair do modo."));
  masterSlider.setColour(juce::Slider::thumbColourId, tokens::text);
  masterSlider.setColour(juce::Slider::trackColourId, tokens::accent);
  masterSlider.onValueChange = [this]
  {
    const double db = masterSlider.getValue();
    session.engine().setBusGainDb("bus.pa", db);
    // Em Espetáculo só o motor muda; o JSON sincroniza ao sair do modo.
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == "bus.pa") { b.gainDb = db; break; }
    session.store().markDirty();
  };
  addAndMakeVisible(masterLabel);
  addAndMakeVisible(masterSlider);

  auto* rearm = new juce::TextButton(cuedeck::u8s(u8"Rearmar"));
  rearm->setComponentID("rearm");
  rearm->setWantsKeyboardFocus(false);
  rearm->setMouseClickGrabsKeyboardFocus(false);
  rearm->setTooltip(cuedeck::u8s(u8"Rearmar — R (só com PANIC activo)"));
  rearm->setColour(juce::TextButton::buttonColourId, tokens::warning);
  rearm->setColour(juce::TextButton::textColourOffId, tokens::background);
  rearm->onClick = [this]
  {
    session.engine().clearPanic();
    refreshAll();
  };
  addChildComponent(rearm);

  setWantsKeyboardFocus(true);
  addKeyListener(&transportKeyLatch);

  wireCallbacks();
  showView(cuedeck::app::AppView::Cues);
  setSize(1440, 900);
  startTimerHz(15);
  refreshAll();
}

MainComponent::~MainComponent()
{
  stopTimer();
  removeKeyListener(&transportKeyLatch);
  delete rearmButton(*this);
  cueInspectorViewport.setViewedComponent(nullptr, false);
  session.shutdown();
}

void MainComponent::wireCallbacks()
{
  sideNav.onViewChanged = [this](cuedeck::app::AppView v) { showView(v); };

  topBar.onModeChanged = [this](int mode)
  {
    using cuedeck::app::SessionMode;
    switch (mode)
    {
      case 1:
      {
        session.setMode(SessionMode::Espetaculo);
        const auto pf = session.runPreflight();
        statusBar.setText(cuedeck::u8s(u8"Espetáculo · ") + pf.status
                            + cuedeck::u8s(u8" Autosave desligado."),
                          juce::dontSendNotification);
        break;
      }
      case 2: session.setMode(SessionMode::Ensaio); break;
      default: session.setMode(SessionMode::Preparacao); break;
    }
    refreshAll();
  };

  transportBar.onGo = [this] { onGo(); };
  transportBar.onPause = [this] { onPause(); };
  transportBar.onStop = [this] { onStop(); };
  transportBar.onPanic = [this] { onPanic(); };

  saveButton.onClick = [this] { onSave(); };
  saveAsButton.onClick = [this] { onSaveAs(); };
  loadButton.onClick = [this] { onLoad(); };
  importButton.onClick = [this] { onImportCueMedia(); };
  pluginButton.onClick = [this] { onOpenPlugin(); };

  cuesView.onCueSelected = [this](int row)
  {
    session.cues().selectByIndex(row);
    // Ensaio: saltar secções — a selecção arma a standby sem alterar o JSON.
    if (session.mode() == cuedeck::app::SessionMode::Ensaio)
      session.cues().armStandby(row);
    if (const auto* cue = session.cues().selectedCue())
      if (! cue->type.trim().equalsIgnoreCase("Group")
          && ! cue->type.trim().equalsIgnoreCase("Playlist"))
        groupCandidateId = cue->id;
    refreshAll();
  };
  cueInspector.onGroupChildrenChanged = [this](const juce::String& groupId,
                                               const std::vector<juce::String>& childIds)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se editam grupos."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().updateCueChildren(groupId, childIds))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(groupId);
    refreshAll();
  };
  cueInspector.onGroupModeChanged = [this](const juce::String& cueId, const juce::String& mode)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se editam grupos."),
                        juce::dontSendNotification);
      return;
    }
    juce::String stored("Parallel");
    if (mode.equalsIgnoreCase("Sequential") || mode.equalsIgnoreCase("Sequencial"))
      stored = "Sequential";
    else if (mode.equalsIgnoreCase("Stems"))
      stored = "Stems";
    for (auto& cue : session.store().getProjectMutable().cues)
    {
      if (cue.id != cueId)
        continue;
      cue.groupMode = stored;
      session.store().markDirty();
      session.cues().setCues(session.store().getProject().cues);
      session.cues().selectById(cueId);
      refreshAll();
      return;
    }
  };
  cueInspector.onDurationChanged = [this](const juce::String& cueId, double durationSec)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se altera a duração das cues."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().updateCueDuration(cueId, durationSec))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  timelineView.onSplitClip = [this](const juce::String& clipId, double timeSec)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se edita a timeline."),
                        juce::dontSendNotification);
      return false;
    }
    auto& doc = session.edit();
    if (! doc.splitClip(clipId, timeSec))
      return false;
    session.store().getProjectMutable().editor = doc;
    session.store().markDirty();
    timelineView.setDocument(doc);
    refreshAll();
    return true;
  };

  cuesView.onArmStandby = [this](int row)
  {
    session.cues().armStandby(row);
    refreshAll();
  };
  cuesView.onDeleteCue = [this](int row)
  {
    if (row < 0 || row >= (int) session.store().getProject().cues.size())
      return;
    const auto cueId = session.store().getProject().cues[(size_t) row].id;
    juce::String error;
    if (! session.removeCue(cueId, error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onDuplicateCue = [this](int row)
  {
    if (row < 0 || row >= (int) session.store().getProject().cues.size())
      return;
    const auto cueId = session.store().getProject().cues[(size_t) row].id;
    juce::String error;
    if (session.duplicateCue(cueId, error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertBlankCue = [this]
  {
    juce::String error;
    if (session.insertBlankAudioCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertWaitCue = [this]
  {
    juce::String error;
    if (session.insertWaitCue(error, 1.0).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onMoveCue = [this](int row, int delta)
  {
    if (row < 0 || row >= (int) session.store().getProject().cues.size())
      return;
    const auto cueId = session.store().getProject().cues[(size_t) row].id;
    juce::String error;
    if (! session.moveCue(cueId, delta, error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertMarkerCue = [this]
  {
    juce::String error;
    if (session.insertMarkerCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onCycleTransition = [this](int row)
  {
    if (row < 0 || row >= (int) session.store().getProject().cues.size())
      return;
    const auto cueId = session.store().getProject().cues[(size_t) row].id;
    juce::String error;
    if (! session.cycleCueTransition(cueId, error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onRenumberCues = [this]
  {
    juce::String error;
    if (! session.renumberCuesSequential(error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertGroupCue = [this]
  {
    juce::String error;
    if (session.insertGroupCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertPlaylistCue = [this]
  {
    juce::String error;
    if (session.insertPlaylistCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertSnapshotCue = [this]
  {
    juce::String error;
    if (session.insertSnapshotCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertFadeCue = [this]
  {
    juce::String error;
    if (session.insertFadeCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertMidiSendCue = [this]
  {
    juce::String error;
    if (session.insertMidiSendCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertTimecodeCue = [this]
  {
    juce::String error;
    if (session.insertTimecodeCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertStopCue = [this]
  {
    juce::String error;
    if (session.insertStopCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertPauseCue = [this]
  {
    juce::String error;
    if (session.insertPauseCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onInsertResumeCue = [this]
  {
    juce::String error;
    if (session.insertResumeCue(error).isEmpty())
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onCycleGroupMode = [this](int row)
  {
    if (row < 0 || row >= (int) session.store().getProject().cues.size())
      return;
    const auto cueId = session.store().getProject().cues[(size_t) row].id;
    juce::String error;
    if (! session.cycleGroupMode(cueId, error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onAppendCandidateChild = [this]
  {
    const auto* parent = session.cues().selectedCue();
    if (parent == nullptr || groupCandidateId.isEmpty())
    {
      statusBar.setText(cuedeck::u8s(u8"Seleccione um Group/Playlist e tenha um candidato na lista."),
                        juce::dontSendNotification);
      return;
    }
    juce::String error;
    if (! session.appendCueChild(parent->id, groupCandidateId, error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onRemoveCandidateChild = [this]
  {
    const auto* parent = session.cues().selectedCue();
    if (parent == nullptr || groupCandidateId.isEmpty())
    {
      statusBar.setText(cuedeck::u8s(u8"Seleccione um Group/Playlist e um candidato membro."),
                        juce::dontSendNotification);
      return;
    }
    juce::String error;
    if (! session.removeCueChild(parent->id, groupCandidateId, error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };

  cueInspector.onNameChanged = [this](const juce::String& cueId, const juce::String& newName)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se renomeiam cues."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().renameCue(cueId, newName))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onNumberChanged = [this](const juce::String& cueId, const juce::String& newNumber)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se alteram números de cue."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().updateCueNumber(cueId, newNumber))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onColourChanged = [this](const juce::String& cueId, const juce::String& colourHex)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se alteram cores de cue."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().updateCueColour(cueId, colourHex))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onNotesChanged = [this](const juce::String& cueId, const juce::String& notes)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se alteram notas de cue."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().updateCueNotes(cueId, notes))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onMediaPathChanged = [this](const juce::String& cueId, const juce::String& mediaPath)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se alteram parâmetros de cue."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().updateCueMediaPath(cueId, mediaPath))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onGainFadeChanged = [this](const juce::String& cueId, double gain, double fade)
  {
    // Em Espetáculo o ganho ao vivo continua; a definição gravada não muda.
    if (session.mode() != cuedeck::app::SessionMode::Espetaculo)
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
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se altera a saída das cues."),
                        juce::dontSendNotification);
      return;
    }
    session.store().updateCueOutput(cueId, busId);
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
  };
  cueInspector.onRegionChanged = [this](const juce::String& cueId,
                                        double startSec,
                                        double endSec,
                                        double fadeInSec,
                                        double fadeOutSec,
                                        bool loop,
                                        const juce::String& transition)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se altera a região das cues."),
                        juce::dontSendNotification);
      return;
    }
    if (! session.store().updateCueRegion(cueId, startSec, endSec,
                                          fadeInSec, fadeOutSec, loop, transition))
      return;

    // setCues repõe a selecção na primeira linha; volta ao cue editado.
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };

  cueLibrary.onAssign = [this](const juce::String& path)
  {
    const juce::File file = juce::File::isAbsolutePath(path)
                              ? juce::File(path)
                              : cuedeck::media::MediaLibrary::resolvePath(path);
    juce::String error;
    session.assignFileToSelectedCue(file, error);
    refreshAll();
    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
  };

  mixerToggle.onClick = [this]
  {
    cuesMixerOpen = ! cuesMixerOpen;
    styleMixerToggle();
    resized();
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
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == busId) { b.gainDb = db; break; }
    session.store().markDirty();
  };

  mixerView.onMute = [this](const juce::String& busId, bool muted)
  {
    session.engine().setBusMuted(busId, muted);
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == busId) { b.muted = muted; break; }
    session.store().markDirty();
  };

  mixerView.onSolo = [this](const juce::String& busId, bool solo)
  {
    session.engine().setBusSolo(busId, solo);
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    for (auto& b : session.store().getProjectMutable().buses)
      if (b.id == busId) { b.solo = solo; break; }
    session.store().markDirty();
  };

  settingsView.onApply = [this](int sr, int buf)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se aplicam dispositivos nem o buffer."),
                        juce::dontSendNotification);
      return;
    }
    session.store().getProjectMutable().stopAllFadeSec = settingsView.getDraftStopAllFadeSec();
    session.store().markDirty();
    juce::String error;
    session.applyAudioSettings(sr, buf, settingsView.getSelectedDeviceName(), error);
    juce::String midiError;
    session.applyMidiInputDevice(settingsView.getSelectedMidiInputId(),
                                 settingsView.getSelectedMidiInputName(),
                                 midiError);
    juce::String midiOutError;
    session.applyMidiOutputDevice(settingsView.getSelectedMidiOutputId(),
                                  settingsView.getSelectedMidiOutputName(),
                                  midiOutError);
    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else if (midiError.isNotEmpty())
      statusBar.setText(midiError, juce::dontSendNotification);
    else if (midiOutError.isNotEmpty())
      statusBar.setText(midiOutError, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };

  settingsView.onCancel = [this] { refreshAll(); };
  settingsView.onStartMasterRecording = [this]
  {
    juce::String error;
    session.startMasterRecording(error);
    refreshAll();
  };
  settingsView.onStopMasterRecording = [this]
  {
    session.stopMasterRecording();
    refreshAll();
  };
  settingsView.onCancelMasterRecording = [this]
  {
    session.cancelMasterRecording();
    refreshAll();
  };
  settingsView.onMidiLearnStart = [this](int commandId)
  {
    using cuedeck::control::Command;
    if (commandId == 5)
    {
      session.midi().beginLearnArmStandby();
      refreshAll();
      return;
    }
    Command cmd = Command::Go;
    if (commandId == 2) cmd = Command::StopAll;
    else if (commandId == 3) cmd = Command::Panic;
    else if (commandId == 4) cmd = Command::PauseAll;
    session.midi().beginLearn(cmd);
    refreshAll();
  };
  settingsView.onMidiLearnCancel = [this]
  {
    session.midi().cancelLearn();
    refreshAll();
  };
  settingsView.onMidiClockOutToggle = [this](bool enabled)
  {
    session.midiClockOut().setEnabled(enabled);
    session.store().getProjectMutable().midiClockOutEnabled = enabled;
    session.store().getProjectMutable().midiClockOutBpm = session.midiClockOut().bpm();
    session.store().markDirty();
    if (! enabled)
      session.midiClockOut().stop();
    refreshAll();
  };
  settingsView.onMidiClockOutStart = [this]
  {
    session.midiClockOut().setEnabled(true);
    session.midiClockOut().start();
    refreshAll();
  };
  settingsView.onMidiClockOutContinue = [this]
  {
    session.midiClockOut().setEnabled(true);
    session.midiClockOut().continuePlayback();
    refreshAll();
  };
  settingsView.onMidiClockOutStop = [this]
  {
    session.midiClockOut().stop();
    refreshAll();
  };
  settingsView.onPrimaryClockLossPolicyChanged = [this](const juce::String& policyId)
  {
    session.setPrimaryClockLossPolicy(policyId);
    refreshAll();
  };
  settingsView.onExportDiagnostic = [this]
  {
    juce::File out;
    juce::String error;
    if (! session.exportDiagnostic(out, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onExportCueSheet = [this]
  {
    juce::File out;
    juce::String error;
    if (! session.exportCueSheet(out, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onExportMidiMap = [this]
  {
    juce::File out;
    juce::String error;
    if (! session.exportMidiMap(out, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onCopyProjectPath = [this]
  {
    const auto path = session.demoProjectPath().getFullPathName();
    juce::SystemClipboard::copyTextToClipboard(path);
    statusBar.setText(cuedeck::u8s(u8"Caminho do projecto na área de transferência: ") + path,
                      juce::dontSendNotification);
  };
  settingsView.onRestoreBackup = [this]
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se restaura backup."),
                        juce::dontSendNotification);
      return;
    }
    juce::String error;
    if (! session.restoreProjectFromBackup(error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onOpenRecentProject = [this](const juce::File& file)
  {
    juce::String error;
    if (! session.loadProjectFromFile(file, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onProjectNameChanged = [this](const juce::String& name)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se renomeia o projecto."),
                        juce::dontSendNotification);
      return;
    }
    if (name.isEmpty() || ! session.store().setProjectName(name))
      return;
    refreshAll();
  };
  settingsView.onClearRecentProjects = [this]
  {
    session.clearRecentProjects();
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onResetDemoProject = [this]
  {
    juce::String error;
    if (! session.resetToDemoProject(error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onResetBlankProject = [this]
  {
    juce::String error;
    if (! session.resetToBlankProject(error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onJumpFirstPreflightCue = [this]
  {
    const auto cueId = settingsView.firstPreflightCueId();
    if (cueId.isEmpty())
    {
      statusBar.setText(cuedeck::u8s(u8"Nenhum aviso de preflight aponta para uma cue."),
                        juce::dontSendNotification);
      return;
    }
    showView(cuedeck::app::AppView::Cues);
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    if (session.mode() == cuedeck::app::SessionMode::Ensaio)
      session.cues().armStandbyById(cueId);
    statusBar.setText(cuedeck::u8s(u8"Preflight → cue seleccionada."),
                      juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onRelinkMedia = [this]
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se religam ficheiros de media."),
                        juce::dontSendNotification);
      return;
    }
    auto chooser = std::make_shared<juce::FileChooser>(
      cuedeck::u8s(u8"Pasta para religar media (Cancelar = só assets/demo)"),
      juce::File(),
      "*",
      true,
      false,
      nullptr);
    constexpr auto flags = juce::FileBrowserComponent::openMode
                         | juce::FileBrowserComponent::canSelectDirectories;
    chooser->launchAsync(flags, [this, chooser](const juce::FileChooser& fc)
    {
      juce::String error;
      const auto folder = fc.getResult();
      // Cancelar: pasta inválida → só assets/demo (+ imported).
      session.relinkMissingMedia(error, folder);
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
      refreshAll();
    });
  };
  settingsView.onCaptureSnapshot = [this]
  {
    const auto stamp = juce::Time::getCurrentTime().formatted("%Y-%m-%d %H:%M");
    const auto id = session.captureBusGainsSnapshot(cuedeck::u8s(u8"Captura ") + stamp);
    statusBar.setText(id.isNotEmpty() ? session.lastStatus()
                                      : cuedeck::u8s(u8"Captura de snapshot falhou."),
                      juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onRemoveLastSnapshot = [this]
  {
    juce::String error;
    if (! session.removeLastSnapshot(error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  settingsView.onPruneOrphanChildren = [this]
  {
    juce::String error;
    if (! session.pruneOrphanChildren(error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
}

void MainComponent::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
}

void MainComponent::resized()
{
  auto area = getLocalBounds();
  topBar.setBounds(area.removeFromTop(56));
  if (auto* rearm = rearmButton(*this))
  {
    constexpr int rearmW = 96;
    constexpr int rearmH = 26;
    rearm->setBounds((getWidth() - rearmW) / 2, (56 - rearmH) / 2, rearmW, rearmH);
    rearm->toFront(false);
  }
  transportBar.setBounds(area.removeFromBottom(88));

  auto utility = area.removeFromBottom(40).reduced(12, 4);
  saveButton.setBounds(utility.removeFromLeft(80));
  utility.removeFromLeft(4);
  saveAsButton.setBounds(utility.removeFromLeft(110));
  utility.removeFromLeft(4);
  loadButton.setBounds(utility.removeFromLeft(80));
  utility.removeFromLeft(6);
  importButton.setBounds(utility.removeFromLeft(130));
  utility.removeFromLeft(6);
  pluginButton.setBounds(utility.removeFromLeft(130));
  utility.removeFromLeft(8);
  const int noteRoom = juce::jmax(0, utility.getWidth() - 78 - 180 - 140);
  pluginHostNote.setBounds(utility.removeFromLeft(juce::jmin(460, noteRoom)));
  utility.removeFromLeft(8);
  masterLabel.setBounds(utility.removeFromLeft(78));
  masterSlider.setBounds(utility.removeFromLeft(180));
  utility.removeFromLeft(8);
  statusBar.setBounds(utility);

  sideNav.setBounds(area.removeFromLeft(112));

  if (session.currentView() == cuedeck::app::AppView::Cues)
  {
    layoutCuesWorkspace(area);
    return;
  }

  cueLibrary.setVisible(false);
  cueInspector.setVisible(false);
  cueInspectorViewport.setVisible(false);
  mixerToggle.setVisible(false);

  if (activeCentre != nullptr)
    activeCentre->setBounds(area);
}

void MainComponent::layoutCuesWorkspace(juce::Rectangle<int> area)
{
  cueLibrary.setVisible(true);
  cueInspector.setVisible(true);
  cueInspectorViewport.setVisible(true);
  mixerToggle.setVisible(true);
  cuesView.setVisible(true);

  if (cuesMixerOpen)
  {
    constexpr int minColumns = 220;
    int dock = kMixerDockHeight;
    if (area.getHeight() - dock - kMixerToggleHeight < minColumns)
      dock = juce::jmax(150, area.getHeight() - kMixerToggleHeight - minColumns);
    dock = juce::jlimit(0, juce::jmax(0, area.getHeight() - kMixerToggleHeight), dock);
    mixerView.setVisible(true);
    mixerView.setBounds(area.removeFromBottom(dock).reduced(8, 4));
  }
  else
  {
    mixerView.setVisible(false);
  }

  auto toggleRow = area.removeFromBottom(kMixerToggleHeight);
  mixerToggle.setBounds(toggleRow.reduced(8, 2).removeFromLeft(108));

  const int libraryW = juce::jmin(kCueLibraryWidth, juce::jmax(0, area.getWidth() - 280));
  cueLibrary.setBounds(area.removeFromLeft(libraryW));

  const int inspectorW = juce::jmin(kCueInspectorWidth, juce::jmax(0, area.getWidth() - 200));
  const auto inspectorBounds = area.removeFromRight(inspectorW);
  cueInspectorViewport.setBounds(inspectorBounds);

  const int contentH = cueInspector.preferredContentHeight();
  const int viewH = juce::jmax(1, cueInspectorViewport.getHeight());
  const bool needsScroll = contentH > viewH;
  const int scrollW = needsScroll ? cueInspectorViewport.getScrollBarThickness() : 0;
  const int innerW = juce::jmax(1, inspectorBounds.getWidth() - scrollW);
  const int innerH = juce::jmax(viewH, contentH);
  if (cueInspector.getWidth() != innerW || cueInspector.getHeight() != innerH)
    cueInspector.setSize(innerW, innerH);

  cuesView.setBounds(area);
}

void MainComponent::styleMixerToggle()
{
  mixerToggle.setColour(juce::TextButton::buttonColourId,
                        cuesMixerOpen ? tokens::accent : tokens::surface);
  mixerToggle.setColour(juce::TextButton::textColourOffId,
                        cuesMixerOpen ? tokens::background : tokens::text);
  mixerToggle.setColour(juce::TextButton::textColourOnId, tokens::background);
  mixerToggle.setTooltip(cuesMixerOpen
                           ? cuedeck::u8s(u8"Ocultar mixer na vista de cues")
                           : cuedeck::u8s(u8"Mostrar mixer na vista de cues"));
}

void MainComponent::showView(cuedeck::app::AppView view)
{
  session.setView(view);
  sideNav.setCurrentView(view);

  const bool cues = view == cuedeck::app::AppView::Cues;
  cuesView.setVisible(cues);
  cueLibrary.setVisible(cues);
  cueInspector.setVisible(cues);
  cueInspectorViewport.setVisible(cues);
  mixerToggle.setVisible(cues);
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
  constexpr double kTick = 1.0 / 15.0;
  session.tick(kTick);
  if (session.engine().activeVoiceCount() > 0)
    timelineClockSec += kTick;

  // Autosave em background: só se dirty; nunca em Espetáculo (show ao vivo).
  autosaveAccumSec += kTick;
  if (autosaveAccumSec >= 30.0)
  {
    autosaveAccumSec = 0.0;
    if (session.store().isDirty()
        && session.mode() != cuedeck::app::SessionMode::Espetaculo)
    {
      juce::String error;
      if (session.saveProject(error) && error.isEmpty())
        statusBar.setText(cuedeck::u8s(u8"Autosave concluído."), juce::dontSendNotification);
      else if (error.isNotEmpty())
        statusBar.setText(cuedeck::u8s(u8"Autosave falhou: ") + error, juce::dontSendNotification);
    }
  }

  refreshAll();
}

void MainComponent::refreshAll()
{
  const auto& project = session.store().getProject();
  const auto voices = session.engine().getVoiceSnapshots();
  const auto meters = session.engine().getBusMeters();

  {
    const auto fileName = session.demoProjectPath().getFileName();
    topBar.setProjectName(fileName.isNotEmpty()
                            ? (project.name + " · " + fileName)
                            : project.name);
  }
  topBar.setSaved(! session.store().isDirty());
  if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
  {
    juce::String title = "CueDeck";
    if (project.name.trim().isNotEmpty())
      title += " — " + project.name.trim();
    if (session.store().isDirty())
      title += " *";
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      title += cuedeck::u8s(u8" · Espetáculo");
    window->setName(title);
  }
  topBar.setEngineInfo(juce::String(session.engine().sampleRate()) + cuedeck::u8s(u8" Hz · ")
                       + juce::String(session.engine().bufferSize()) + cuedeck::u8s(u8" · ")
                       + juce::String((int) project.cues.size()) + cuedeck::u8s(u8" cues · ")
                       + juce::String(session.engine().activeVoiceCount()) + cuedeck::u8s(u8"/")
                       + juce::String(cuedeck::audio::AudioEngine::kMaxVoices) + cuedeck::u8s(u8" · ")
                       + session.engine().deviceStatus()
                       + cuedeck::u8s(u8" · ")
                       + session.engine().secondaryStatus());
  topBar.setTimecode(juce::String(session.timecode().getDisplayString()));
  topBar.setTimecodeMeta(session.timecode().frameRate(), session.timecode().isLocked());

  if (const auto* next = session.cues().standbyCue())
  {
    // Nº + tipo + nome — leitura rápida no GO (show).
    const auto typeLabel = [&]() -> juce::String
    {
      const auto t = next->type.trim();
      if (t.isEmpty() || t.equalsIgnoreCase("Audio") || t.equalsIgnoreCase(cuedeck::u8s(u8"Áudio")))
        return cuedeck::u8s(u8"Áudio");
      if (t.equalsIgnoreCase("Wait")) return "Wait";
      if (t.equalsIgnoreCase("Group")) return "Group";
      if (t.equalsIgnoreCase("Playlist")) return "Playlist";
      if (t.equalsIgnoreCase("Fade")) return "Fade";
      if (t.equalsIgnoreCase("Stop")) return "StopAll";
      if (t.equalsIgnoreCase("Pause")) return "PauseAll";
      if (t.equalsIgnoreCase("Resume")) return "ResumeAll";
      if (t.equalsIgnoreCase("Snapshot") || t.equalsIgnoreCase("Recall")) return "Snapshot";
      if (t.equalsIgnoreCase("MidiSend")) return "MIDI";
      if (t.equalsIgnoreCase("Timecode")) return "TC";
      if (t.equalsIgnoreCase("Marker") || t.equalsIgnoreCase("Note")) return "Marcador";
      if (t.equalsIgnoreCase("OscSend")) return "OSC";
      return t;
    }();
    transportBar.setNextCueText(next->number + " · " + typeLabel
                                + cuedeck::u8s(u8" — ") + next->name);
    double left = next->durationSec;
    for (const auto& voice : voices)
    {
      if (voice.label.startsWith(next->number))
      {
        const double total = voice.lengthSec > 0.0 ? voice.lengthSec : next->durationSec;
        left = juce::jmax(0.0, total - voice.positionSec);
        break;
      }
    }
    const int totalTenths = (int) std::llround(left * 10.0);
    const int mins = totalTenths / 600;
    const int secs = (totalTenths / 10) % 60;
    const int tenths = totalTenths % 10;
    transportBar.setRemainingText(cuedeck::u8s(u8"Restante ")
                                  + juce::String::formatted("%02d:%02d.%d", mins, secs, tenths));
  }
  else
  {
    transportBar.setNextCueText(cuedeck::u8s(u8"(nenhuma)"));
    transportBar.setRemainingText({});
  }

  // Countdown de Wait activa (amostras no motor → UI). Tem prioridade sobre «Restante» da standby.
  {
    const auto waits = session.engine().getActiveWaits();
    if (! waits.empty())
    {
      const auto& w = waits.front();
      juce::String waitLabel = "Wait";
      for (const auto& cue : project.cues)
      {
        if (cue.id != w.cueId)
          continue;
        waitLabel = cue.number + cuedeck::u8s(u8" · Wait — ") + cue.name;
        break;
      }
      const int totalTenths = (int) std::llround(w.remainingSec * 10.0);
      const int mins = totalTenths / 600;
      const int secs = (totalTenths / 10) % 60;
      const int tenths = totalTenths % 10;
      transportBar.setRemainingText(waitLabel + cuedeck::u8s(u8" · resta ")
                                    + juce::String::formatted("%02d:%02d.%d", mins, secs, tenths));
    }
  }

  cuesView.setShowLiveHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  cuesView.refresh(project.cues, session.cues().selectedIndex(), voices);
  cuesView.setStandbyIndex(session.cues().standbyIndex());
  cueLibrary.setEntries(session.library().getEntries());

  juce::String candidateLabel;
  if (groupCandidateId.isNotEmpty())
  {
    bool candidateExists = false;
    for (const auto& cue : project.cues)
    {
      if (cue.id != groupCandidateId)
        continue;
      candidateExists = true;
      candidateLabel = cue.number.isNotEmpty() ? cue.number + "  " + cue.name : cue.name;
      break;
    }
    if (! candidateExists)
      groupCandidateId.clear();
  }
  cueInspector.setShowLockedHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  cueLibrary.setShowLockedHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  cueInspector.setCatalogue(project.cues);
  cueInspector.setCandidateMember(groupCandidateId, candidateLabel);

  if (const auto* sel = session.cues().selectedCue())
    cueInspector.setCue(sel);
  else
    cueInspector.setCue(nullptr);

  if (cueInspectorViewport.isVisible() && cueInspector.getWidth() > 0)
  {
    const int inspectorH = juce::jmax(cueInspectorViewport.getHeight(),
                                       cueInspector.preferredContentHeight());
    if (inspectorH != cueInspector.getHeight())
      cueInspector.setSize(cueInspector.getWidth(), inspectorH);
  }

  juce::StringArray outs;
  for (const auto& b : project.buses)
    outs.add(b.name);
  cueInspector.setOutputOptions(outs);

  padsView.setShowLiveHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  padsView.refresh(session.pads(), voices, lastHighlightedPad);
  timelineView.setShowLockedHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  timelineView.setDocument(session.edit());
  timelineView.refresh(timelineClockSec, session.engine().activeVoiceCount() > 0);
  mixerView.setLiveShowHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  {
    // Em Espetáculo o motor é a fonte de verdade; o JSON só sincroniza ao sair.
    auto liveBuses = project.buses;
    for (auto& b : liveBuses)
    {
      b.gainDb = session.engine().getBusGainDb(b.id);
      b.muted = session.engine().isBusMuted(b.id);
      b.solo = session.engine().isBusSolo(b.id);
    }
    mixerView.refresh(liveBuses, meters);

    if (! masterSlider.isMouseButtonDown())
    {
      const double paDb = session.engine().getBusGainDb("bus.pa");
      if (std::abs(masterSlider.getValue() - paDb) > 0.05)
        masterSlider.setValue(paDb, juce::dontSendNotification);
    }
  }
  routingView.setShowLockedHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  routingView.refresh(project.buses, project.routing);
  settingsView.refresh(project.sampleRate, project.bufferSize,
                       session.engine().getAvailableDeviceNames());
  settingsView.setStopAllFadeSec(project.stopAllFadeSec > 0.0 ? project.stopAllFadeSec : 0.1);
  {
    const auto preferredMidiId = project.midiInputDeviceId.isNotEmpty()
                                   ? project.midiInputDeviceId
                                   : session.currentMidiInputDeviceId();
    settingsView.setMidiInputDevices(session.availableMidiInputNames(),
                                     session.availableMidiInputIds(),
                                     preferredMidiId);
    const auto preferredMidiOutId = project.midiOutputDeviceId.isNotEmpty()
                                      ? project.midiOutputDeviceId
                                      : session.currentMidiOutputDeviceId();
    settingsView.setMidiOutputDevices(session.availableMidiOutputNames(),
                                      session.availableMidiOutputIds(),
                                      preferredMidiOutId);
  }
  settingsView.setSyncLocked(session.timecode().isLocked());
  settingsView.setPrimaryClockLossPolicy(session.primaryClockLossPolicy());
  settingsView.setPrimaryClockLossStatus(session.primaryClockLossStatus());
  {
    juce::StringArray recent;
    for (const auto& f : session.recentProjects().entries())
      recent.add(f.getFullPathName());
    settingsView.setRecentProjects(recent);
    settingsView.setSnapshotCount((int) project.snapshots.size());
    settingsView.setProjectName(project.name);
    settingsView.setShowLockedHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  }
  {
    auto secondary = session.engine().secondaryStatus();
    if (session.engine().hasSecondaryOpen())
    {
      secondary += cuedeck::u8s(u8" | overflow=")
                   + juce::String((juce::int64) session.engine().secondaryOverflowFrames())
                   + cuedeck::u8s(u8" underflowblocos=")
                   + juce::String((juce::int64) session.engine().secondaryUnderflowBlocks());
    }
    settingsView.setSecondaryDeviceStatus(secondary);
  }
  settingsView.setMidiInputStatus(session.midiInputStatus());
  if (session.midi().isLearning())
  {
    if (session.midi().isLearningArmStandby())
    {
      settingsView.setMidiLearnStatus(
        cuedeck::u8s(u8"MIDI Learn: prima uma nota para Armar standby (não toca)."),
        true);
    }
    else
    {
      juce::String target = "GO";
      if (auto t = session.midi().learnTarget())
      {
        using cuedeck::control::Command;
        if (*t == Command::StopAll) target = "Stop";
        else if (*t == Command::Panic) target = "Panic";
        else if (*t == Command::PauseAll) target = "Pause";
      }
      settingsView.setMidiLearnStatus(cuedeck::u8s(u8"MIDI Learn: prima uma nota ou CC para ")
                                        + target + ".",
                                      true);
    }
  }
  else
  {
    settingsView.setMidiLearnStatus(cuedeck::u8s(u8"MIDI Learn: inactivo."), false);
  }
  settingsView.setMidiClockStatus(session.midiClockStatus());
  settingsView.setMidiClockOutEnabled(session.midiClockOut().isEnabled(),
                                      session.midiClockOut().isRunning());
  settingsView.setMtcStatus(session.mtcStatus() + " · " + session.mscStatus()
                            + " · " + session.mmcStatus()
                            + " · " + session.midiOutputFeedbackStatus());
  if (session.currentView() == cuedeck::app::AppView::Settings)
  {
    const auto preflight = session.runPreflight();
    juce::StringArray lines;
    juce::StringArray cueIds;
    for (const auto& item : preflight.items)
    {
      const auto prefix = item.severity == cuedeck::app::PreflightSeverity::Block
                            ? cuedeck::u8s(u8"Bloqueio: ")
                            : cuedeck::u8s(u8"Aviso: ");
      lines.add(prefix + item.message);
      cueIds.add(item.cueId);
    }
    settingsView.setPreflightLines(lines, cueIds);
  }
  settingsView.setMasterRecordingStatus(session.masterRecordingStatus(),
                                        session.isMasterRecording());
  if (auto* rearm = rearmButton(*this))
  {
    const bool panicked = session.engine().isPanicked();
    rearm->setVisible(panicked);
    if (panicked)
      rearm->toFront(false);
  }
  if (session.engine().isPanicked())
    statusBar.setText(cuedeck::u8s(u8"PANIC activo. Prima Rearmar antes do GO."),
                      juce::dontSendNotification);
  else
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
  // Atalho antes do comando: não depende de o campo consumir a tecla.
  // O rato continua a chamar onGo e onPanic directamente.
  if (textEditorHasKeyboardFocus())
    return false;

  // Space sem modificadores = GO. Ctrl+Space = Pause (não dispara GO).
  if (key.getKeyCode() == juce::KeyPress::spaceKey
      && key.getModifiers().isCtrlDown()
      && ! key.getModifiers().isShiftDown()
      && ! key.getModifiers().isAltDown())
  {
    onPause();
    return true;
  }
  // Ctrl+. = Stop (espelha Pause; não é GO).
  if (key == juce::KeyPress('.', juce::ModifierKeys::ctrlModifier, 0)
      && ! key.getModifiers().isShiftDown()
      && ! key.getModifiers().isAltDown())
  {
    onStop();
    return true;
  }
  if (key.getKeyCode() == juce::KeyPress::spaceKey
      && ! key.getModifiers().isAnyModifierKeyDown())
  {
    if (transportKeyLatch.spaceHeld)
      return true;

    transportKeyLatch.spaceHeld = true;
    onGo();
    return true;
  }
  if (key == juce::KeyPress::escapeKey)
  {
    if (transportKeyLatch.escapeHeld)
      return true;

    transportKeyLatch.escapeHeld = true;
    onPanic();
    return true;
  }
  // R sem modificadores: só Rearmar quando há PANIC (nunca é GO).
  if (key.getKeyCode() == 'r'
      && ! key.getModifiers().isAnyModifierKeyDown()
      && session.engine().isPanicked())
  {
    session.engine().clearPanic();
    statusBar.setText(cuedeck::u8s(u8"Motor rearmado."), juce::dontSendNotification);
    refreshAll();
    return true;
  }
  if (key == juce::KeyPress('s', juce::ModifierKeys::ctrlModifier, 0)
      && ! key.getModifiers().isShiftDown())
  {
    onSave();
    return true;
  }
  if (key == juce::KeyPress('o', juce::ModifierKeys::ctrlModifier, 0))
  {
    onLoad();
    return true;
  }
  if (key == juce::KeyPress('e', juce::ModifierKeys::ctrlModifier, 0)
      && ! key.getModifiers().isShiftDown())
  {
    juce::File out;
    juce::String error;
    if (! session.exportCueSheet(out, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    return true;
  }
  if (key == juce::KeyPress('d', juce::ModifierKeys::ctrlModifier | juce::ModifierKeys::shiftModifier, 0))
  {
    juce::File out;
    juce::String error;
    if (! session.exportDiagnostic(out, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    return true;
  }
  if (key == juce::KeyPress('p', juce::ModifierKeys::ctrlModifier, 0)
      && ! key.getModifiers().isShiftDown())
  {
    // showView já faz refreshAll (preflight + barra de estado).
    showView(cuedeck::app::AppView::Settings);
    settingsView.openPreflightPanel();
    return true;
  }
  // Ctrl+1…6: vistas (Cues → Pads → Timeline → Mixer → Routing → Configurações).
  // Comparar KeyPress completo: com Ctrl, getTextCharacter() pode ser 0 no Windows.
  {
    cuedeck::app::AppView view = session.currentView();
    bool switchView = true;
    if (key == juce::KeyPress('1', juce::ModifierKeys::ctrlModifier, 0))
      view = cuedeck::app::AppView::Cues;
    else if (key == juce::KeyPress('2', juce::ModifierKeys::ctrlModifier, 0))
      view = cuedeck::app::AppView::Pads;
    else if (key == juce::KeyPress('3', juce::ModifierKeys::ctrlModifier, 0))
      view = cuedeck::app::AppView::Timeline;
    else if (key == juce::KeyPress('4', juce::ModifierKeys::ctrlModifier, 0))
      view = cuedeck::app::AppView::Mixer;
    else if (key == juce::KeyPress('5', juce::ModifierKeys::ctrlModifier, 0))
      view = cuedeck::app::AppView::Routing;
    else if (key == juce::KeyPress('6', juce::ModifierKeys::ctrlModifier, 0))
      view = cuedeck::app::AppView::Settings;
    else
      switchView = false;
    if (switchView)
    {
      showView(view);
      return true;
    }
  }
  if (juce::CharacterFunctions::toLowerCase(key.getTextCharacter()) == 's'
      && session.currentView() == cuedeck::app::AppView::Timeline
      && ! key.getModifiers().isAnyModifierKeyDown())
  {
    timelineView.splitSelectedClip();
    return true;
  }
  return false;
}

void MainComponent::onGo()
{
  if (session.engine().isPanicked())
  {
    refreshAll();
    return;
  }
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

bool MainComponent::requestQuit(std::function<void()> onConfirmed)
{
  if (! session.store().isDirty())
    return true;

  if (quitDialogOpen)
    return false;

  quitDialogOpen = true;
  auto options = juce::MessageBoxOptions()
                   .withIconType(juce::MessageBoxIconType::WarningIcon)
                   .withTitle(cuedeck::u8s(u8"Alterações por guardar"))
                   .withMessage(cuedeck::u8s(
                     u8"Há alterações não guardadas. Sair sem guardar?"))
                   .withButton(cuedeck::u8s(u8"Sair"), 1)
                   .withButton(juce::MessageBoxButtonOptions {
                                 cuedeck::u8s(u8"Cancelar"), 0 }
                                 .withRole(juce::MessageBoxButtonRole::cancel));

  juce::Component::SafePointer<MainComponent> safe(this);
  juce::AlertWindow::showAsync(options, [safe, onConfirmed](int result)
  {
    if (safe != nullptr)
      safe->quitDialogOpen = false;
    if (result == 1 && onConfirmed)
      onConfirmed();
  });
  return false;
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

void MainComponent::onSaveAs()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se usa Guardar como."),
                      juce::dontSendNotification);
    return;
  }

  const auto startDir = session.demoProjectPath().getParentDirectory().exists()
                          ? session.demoProjectPath().getParentDirectory()
                          : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Guardar projecto CueDeck como…"),
    startDir.getChildFile(session.demoProjectPath().getFileName()),
    "*.json");
  constexpr auto browserFlags = juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting;
  chooser->launchAsync(browserFlags, [this, chooser](const juce::FileChooser& fc)
  {
    auto file = fc.getResult();
    if (file == juce::File())
      return;
    if (! file.hasFileExtension(".json"))
      file = file.withFileExtension(".json");
    juce::String error;
    if (! session.saveProjectToFile(file, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  });
}

void MainComponent::onLoad()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se reabre projecto."),
                      juce::dontSendNotification);
    return;
  }

  const auto startDir = session.demoProjectPath().getParentDirectory().exists()
                          ? session.demoProjectPath().getParentDirectory()
                          : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Reabrir projecto CueDeck"),
    startDir,
    "*.json");
  constexpr auto browserFlags = juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles;
  chooser->launchAsync(browserFlags, [this, chooser](const juce::FileChooser& fc)
  {
    const auto file = fc.getResult();
    if (file == juce::File())
      return;

    juce::String error;
    if (session.loadProjectFromFile(file, error))
    {
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
      refreshAll();
      return;
    }

    juce::String backupError;
    if (session.restoreProjectFromBackup(backupError))
    {
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
      refreshAll();
      return;
    }

    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    refreshAll();
  });
}

void MainComponent::onImportCueMedia()
{
  juce::String error;
  bool ok = false;
  if (session.currentView() == cuedeck::app::AppView::Pads)
  {
    if (lastHighlightedPad < 1)
    {
      statusBar.setText(cuedeck::u8s(u8"Clique num pad e depois em Ficheiro da cue."),
                        juce::dontSendNotification);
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

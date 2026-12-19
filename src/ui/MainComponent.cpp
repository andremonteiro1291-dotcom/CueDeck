#include "MainComponent.h"
#include "app/AppPaths.h"
#include "app/Localization.h"
#include "app/ProjectFileTypes.h"
#include "app/Utf8.h"
#include "persistence/UiWindowStateStore.h"

#include "control/ActionCatalog.h"
#include "control/CommandDispatcher.h"
#include "audio/LoudnessEstimate.h"
#include "media/MediaImporter.h"
#include "media/MediaLibrary.h"
#include "ui/LookAndFeelTokens.h"
#include "ui/TimeFormat.h"
#include "ui/UiRefreshGuard.h"
#include "diagnostics/DebugTrace.h"

#include <cmath>

namespace
{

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
  setLookAndFeel(&lookAndFeel);
  session.initialise();
  // Membros (Settings/SideNav/Welcome) construíram-se antes do load i18n — refrescar já.
  applyUiLanguage();
  session.engine().onPluginEditorClosed = [this]
  {
    session.captureOutputEffectStates();
    session.store().markDirty();
  };
  session.engine().setTestToneGenerator(&testTone);
  testTone.loadSoundcheckAssets(cuedeck::app::Localization::instance().getLanguage());
  session.engine().setWarmReadAheadProvider([this](const juce::String& cueId)
  {
    return prefetchService.warmReadAheadSamples(cueId);
  });
  // Por máquina (AppData); o estado do projecto aplica-se ao abrir um .cuedeck.
  applyWindowState(cuedeck::persistence::UiWindowStateStore::loadMachine());
  for (auto* toggle : { &libraryToggle, &inspectorToggle, &playbackToggle })
  {
    toggle->setColour(juce::TextButton::buttonColourId, tokens::surface);
    toggle->setColour(juce::TextButton::buttonOnColourId, tokens::accent);
    toggle->setColour(juce::TextButton::textColourOffId, tokens::text);
    toggle->setColour(juce::TextButton::textColourOnId, tokens::background);
    toggle->setClickingTogglesState(true);
    toggle->setWantsKeyboardFocus(false);
    addAndMakeVisible(*toggle);
  }
  playbackToggle.setButtonText(cuedeck::u8s(u8"Em reprodução"));
  playbackToggle.setToggleState(playbackOpen, juce::dontSendNotification);
  playbackToggle.onClick = [this] { playbackOpen = playbackToggle.getToggleState(); resized(); };
  playbackTitle.setText(cuedeck::u8s(u8"Em reprodução"), juce::dontSendNotification);
  playbackTitle.setColour(juce::Label::textColourId, tokens::text);
  addAndMakeVisible(playbackTitle);
  playbackViewport.setViewedComponent(&playbackPanel, false);
  playbackViewport.setScrollBarsShown(true, false);
  addAndMakeVisible(playbackViewport);
  libraryToggle.setToggleState(libraryOpen, juce::dontSendNotification);
  inspectorToggle.setToggleState(inspectorOpen, juce::dontSendNotification);
  libraryToggle.onClick = [this] { libraryOpen = libraryToggle.getToggleState(); resized(); };
  inspectorToggle.onClick = [this] { inspectorOpen = inspectorToggle.getToggleState(); resized(); };
  libraryDivider.onMove = [this](int delta)
  {
    if (libraryDivider.vertical)
      libraryWidth = juce::jlimit(160, 640, libraryWidth + delta);
    else
      libraryHeight = juce::jlimit(120, 480, libraryHeight + delta);
    resized();
  };
  inspectorDivider.onMove = [this](int delta)
  {
    // Lateral direita: arrastar para a esquerda aumenta; empilhado em baixo: arrastar para baixo aumenta.
    if (inspectorDivider.vertical)
      inspectorWidth = juce::jlimit(200, 600, inspectorWidth - delta);
    else
      inspectorWidth = juce::jlimit(140, 480, inspectorWidth + delta);
    resized();
  };
  mixerDivider.vertical = false;
  mixerDivider.onMove = [this](int delta) { mixerHeight = juce::jlimit(150, 500, mixerHeight - delta); resized(); };
  for (auto* divider : { &libraryDivider, &inspectorDivider, &mixerDivider })
  {
    divider->setMouseCursor(divider->vertical ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::UpDownResizeCursor);
    addAndMakeVisible(*divider);
  }
  addAndMakeVisible(topBar);
  menuBar.setColour(juce::TextButton::buttonColourId, tokens::panel);
  menuBar.setColour(juce::TextButton::buttonOnColourId, tokens::surface);
  menuBar.setColour(juce::TextButton::textColourOffId, tokens::text);
  menuBar.setColour(juce::TextButton::textColourOnId, tokens::accent);
  addAndMakeVisible(menuBar);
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
  addChildComponent(mixerView);
  addChildComponent(libraryView);
  addChildComponent(settingsView);
  routingView.setEmbeddedInSettings(true);
  // Ponteiro guardado; o painel só é adoptado no separador Áudio (lazy).
  settingsView.setRoutingPanel(&routingView);
  settingsView.onRequestHeavyRefresh = [this](const juce::String& sectionId)
  {
    const bool heavy = sectionId == "audio" || sectionId == "midi" || sectionId == "remoto";
    if (! heavy)
      return;

    settingsView.setBusyLoading(true,
                                sectionId == "audio"
                                  ? cuedeck::u8s(u8"A carregar Áudio (dispositivos / preflight)…")
                                  : (sectionId == "remoto"
                                       ? cuedeck::u8s(u8"A carregar Remoto (rede / QR)…")
                                       : cuedeck::u8s(u8"A carregar MIDI…")));
    juce::Component::SafePointer<MainComponent> safe(this);
    juce::MessageManager::callAsync([safe, sectionId]()
    {
      if (safe == nullptr)
        return;
      safe->refreshSettingsHeavy(sectionId);
      safe->settingsView.setBusyLoading(false);
    });
  };

  mixerToggle.setWantsKeyboardFocus(false);
  mixerToggle.setMouseClickGrabsKeyboardFocus(false);
  styleMixerToggle();

  statusBar.setColour(juce::Label::textColourId, tokens::textSecondary);
  statusBar.setJustificationType(juce::Justification::centredLeft);

  savedToast.setJustificationType(juce::Justification::centred);
  savedToast.setColour(juce::Label::backgroundColourId, tokens::accent);
  savedToast.setColour(juce::Label::textColourId, tokens::background);
  savedToast.setFont(juce::FontOptions(15.0f, juce::Font::bold));
  savedToast.setText(cuedeck::u8s(u8"Configuração guardada com sucesso"), juce::dontSendNotification);
  savedToast.setVisible(false);
  savedToast.setInterceptsMouseClicks(false, false);

  addAndMakeVisible(mixerToggle);
  addAndMakeVisible(statusBar);
  addAndMakeVisible(savedToast);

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

  keyBindings.load();
  settingsView.setKeyBindingStore(&keyBindings);
  settingsView.onKeyBindingsChanged = [] {};

  wireCallbacks();
  showView(cuedeck::app::AppView::Cues);
  setSize(1440, 900);
  startTimerHz(15);
  // Pref. por omissão: servidor HTTP remoto activo ao arrancar.
  if (session.preferences().remoteControlEnabled && ! session.isRemoteControlRunning())
  {
    juce::String remoteErr;
    session.startRemoteControl(session.remoteControlBindAddress(), remoteErr);
  }
  refreshAll();
  showStartupWelcome();
}

MainComponent::~MainComponent()
{
  {
    auto& eng = session.engine();
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "MainComponent.destructor",
        "audio open=" + juce::String(eng.isPrimaryDeviceOpen() ? "yes" : "no")
            + " device=\"" + eng.getPrimaryDeviceName() + "\""
            + " sr=" + juce::String(eng.sampleRate())
            + " buffer=" + juce::String(eng.bufferSize())
            + " voices=" + juce::String(eng.activeVoiceCount())
            + " panicked=" + juce::String(eng.isPanicked() ? "yes" : "no")
            + " lockMiss=" + juce::String((juce::int64) eng.getAudioLockMissCount()),
        true);
  }
  stopTimer();
  settingsView.setRoutingPanel(nullptr);
  menuBar.setModel(nullptr);
  persistWindowStateEverywhere();
  removeKeyListener(&transportKeyLatch);
  delete rearmButton(*this);
  cueInspectorViewport.setViewedComponent(nullptr, false);
  playbackViewport.setViewedComponent(nullptr, false);
  session.shutdown();
  setLookAndFeel(nullptr);
  cuedeck::diagnostics::DebugTrace::logLifecycle("MainComponent.destructor.done");
}

void MainComponent::wireLibraryPanel(CueLibraryPanel& panel)
{
  panel.onImport = [this] { importLibrary(); };
  panel.onImportFolder = [this]
  {
    auto chooser = std::make_shared<juce::FileChooser>(
        cuedeck::u8s(u8"Importar pasta de áudio"), juce::File(), "*");
    chooser->launchAsync(juce::FileBrowserComponent::openMode
                           | juce::FileBrowserComponent::canSelectDirectories,
                         [safe = juce::Component::SafePointer<MainComponent>(this),
                          chooser](const juce::FileChooser& fc)
                         {
                           juce::ignoreUnused(chooser);
                           if (safe == nullptr)
                             return;
                           const auto dir = fc.getResult();
                           if (! dir.isDirectory())
                             return;
                           juce::String error;
                           if (! safe->session.importLibraryFolder(dir, error))
                             safe->statusBar.setText(error.isNotEmpty()
                                                       ? error
                                                       : safe->session.lastStatus(),
                                                     juce::dontSendNotification);
                           else
                             safe->statusBar.setText(safe->session.lastStatus(),
                                                     juce::dontSendNotification);
                           safe->refreshAll();
                         });
  };
  panel.onImportFiles = [this](const juce::StringArray& files) { importLibraryFiles(files); };
  panel.onAssign = [this](const juce::String& path) { applyLibraryMediaPath(path); };
  panel.onAssignToPad = [this](const juce::String& path)
  {
    int padNumber = padsView.selectedPadNumber();
    if (padNumber <= 0)
      padNumber = lastHighlightedPad;
    if (padNumber <= 0)
    {
      statusBar.setText(cuedeck::u8s(u8"Seleccione ou configure um pad primeiro."),
                        juce::dontSendNotification);
      return;
    }
    juce::String error;
    if (! session.assignLibraryPathToPad(padNumber, path, error))
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    padsView.selectPadForConfig(padNumber);
    refreshAll();
  };
  panel.onCreateCue = [this](const juce::String& path)
  {
    juce::String error;
    const auto id = session.insertBlankAudioCue(error);
    if (id.isNotEmpty())
    {
      const auto file = cuedeck::media::MediaLibrary::resolvePath(path);
      session.assignFileToSelectedCue(file, error);
      session.store().renameCue(id, file.getFileNameWithoutExtension());
      session.cues().setCues(session.store().getProject().cues);
      session.cues().selectById(id);
    }
    refreshAll();
    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
  };
  panel.onRenameMedia = [this](const juce::String& path)
  {
    const auto file = cuedeck::media::MediaLibrary::resolvePath(path);
    auto* aw = new juce::AlertWindow(cuedeck::u8s(u8"Renomear ficheiro"),
                                     cuedeck::u8s(u8"Novo nome (sem extensão):"),
                                     juce::AlertWindow::QuestionIcon);
    aw->addTextEditor("name", file.getFileNameWithoutExtension(), cuedeck::u8s(u8"Nome"));
    aw->addButton(cuedeck::u8s(u8"Renomear"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    aw->addButton(cuedeck::u8s(u8"Cancelar"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    aw->enterModalState(true, juce::ModalCallbackFunction::create(
      [safe = juce::Component::SafePointer<MainComponent>(this), path, aw](int r)
      {
        std::unique_ptr<juce::AlertWindow> owned(aw);
        if (safe == nullptr || r != 1)
          return;
        juce::String error;
        if (! safe->session.renameLibraryMedia(path, owned->getTextEditorContents("name"), error))
          safe->statusBar.setText(error, juce::dontSendNotification);
        else
          safe->statusBar.setText(safe->session.lastStatus(), juce::dontSendNotification);
        safe->refreshAll();
      }), true);
  };
  panel.onDuplicateMedia = [this](const juce::StringArray& paths)
  {
    juce::String error;
    if (! session.duplicateLibraryMediaBatch(paths, error))
      statusBar.setText(error.isNotEmpty() ? error : session.lastStatus(),
                        juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  panel.onDeleteMedia = [this](const juce::StringArray& paths)
  {
    if (paths.isEmpty())
      return;
    juce::String msg;
    if (paths.size() == 1)
      msg = cuedeck::u8s(u8"Apagar permanentemente «") + juce::File(paths[0]).getFileName()
          + cuedeck::u8s(u8"»? As cues que o usam ficam sem media.");
    else
      msg = cuedeck::u8s(u8"Apagar permanentemente ") + juce::String(paths.size())
          + cuedeck::u8s(u8" ficheiros? As cues que os usam ficam sem media.");
    juce::AlertWindow::showAsync(
      juce::MessageBoxOptions()
        .withIconType(juce::AlertWindow::WarningIcon)
        .withTitle(cuedeck::u8s(u8"Apagar da biblioteca"))
        .withMessage(msg)
        .withButton(cuedeck::u8s(u8"Apagar"), 1)
        .withButton(cuedeck::u8s(u8"Cancelar"), 0),
      [safe = juce::Component::SafePointer<MainComponent>(this), paths](int r)
      {
        if (safe == nullptr || r != 1)
          return;
        juce::String error;
        if (! safe->session.deleteLibraryMediaBatch(paths, error))
          safe->statusBar.setText(error.isNotEmpty() ? error : safe->session.lastStatus(),
                                  juce::dontSendNotification);
        else
          safe->statusBar.setText(safe->session.lastStatus(), juce::dontSendNotification);
        safe->refreshAll();
      });
  };
  panel.onRevealMedia = [this](const juce::String& path)
  {
    const auto file = cuedeck::media::MediaLibrary::resolvePath(path);
    if (file.existsAsFile())
      file.revealToUser();
    else
      statusBar.setText(cuedeck::u8s(u8"Ficheiro não encontrado."), juce::dontSendNotification);
  };
  panel.onCopyPath = [this](const juce::String& path)
  {
    juce::SystemClipboard::copyTextToClipboard(path);
    statusBar.setText(cuedeck::u8s(u8"Caminho copiado: ") + path, juce::dontSendNotification);
  };
  panel.onReplaceMedia = [this](const juce::String& path)
  {
    const auto wildcard = cuedeck::media::MediaImporter::fileChooserWildcard();
    auto chooser = std::make_shared<juce::FileChooser>(
        cuedeck::u8s(u8"Substituir ficheiro da biblioteca"),
        cuedeck::media::MediaLibrary::resolvePath(path).getParentDirectory(),
        wildcard);
    chooser->launchAsync(juce::FileBrowserComponent::openMode
                           | juce::FileBrowserComponent::canSelectFiles,
                         [safe = juce::Component::SafePointer<MainComponent>(this),
                          path, chooser](const juce::FileChooser& fc)
                         {
                           juce::ignoreUnused(chooser);
                           if (safe == nullptr)
                             return;
                           const auto file = fc.getResult();
                           if (! file.existsAsFile())
                             return;
                           juce::String error;
                           if (! safe->session.replaceLibraryMedia(path, file, error))
                             safe->statusBar.setText(error, juce::dontSendNotification);
                           else
                             safe->statusBar.setText(safe->session.lastStatus(),
                                                     juce::dontSendNotification);
                           safe->refreshAll();
                         });
  };
  panel.onShowProperties = [this](const juce::String& path)
  {
    const auto file = cuedeck::media::MediaLibrary::resolvePath(path);
    juce::String body;
    body << cuedeck::u8s(u8"Caminho: ") << path << "\n";
    body << cuedeck::u8s(u8"Absoluto: ") << file.getFullPathName() << "\n";
    if (file.existsAsFile())
    {
      const auto bytes = file.getSize();
      juce::String sizeText;
      if (bytes >= 1024 * 1024)
        sizeText = juce::String((double) bytes / (1024.0 * 1024.0), 2) + " MB";
      else if (bytes >= 1024)
        sizeText = juce::String((double) bytes / 1024.0, 1) + " KB";
      else
        sizeText = juce::String((int) bytes) + " B";
      body << cuedeck::u8s(u8"Tamanho: ") << sizeText << "\n";
    }
    for (const auto& e : session.library().getEntries())
    {
      if (e.relativePath != path)
        continue;
      body << cuedeck::u8s(u8"Duração: ") << cuedeck::ui::formatDurationClock(e.durationSec) << "\n";
      body << cuedeck::u8s(u8"Canais: ") << juce::String(e.channels) << "\n";
      body << cuedeck::u8s(u8"Sample rate: ") << juce::String((int) std::lround(e.sampleRate))
           << " Hz\n";
      break;
    }
    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon,
                                           cuedeck::u8s(u8"Propriedades"),
                                           body);
  };
}

void MainComponent::wireCallbacks()
{
  sideNav.onViewChanged = [this](cuedeck::app::AppView v) { showView(v); };

  topBar.onModeChanged = [this](int mode)
  {
    using cuedeck::app::SessionMode;
    if (mode == 1)
    {
      session.engine().stopTestTone();
      session.setMode(SessionMode::Espetaculo);
      const auto pf = session.runPreflight();
      statusBar.setText(cuedeck::u8s(u8"Espetáculo · ") + pf.status
                          + cuedeck::u8s(u8" Autosave desligado."),
                        juce::dontSendNotification);
    }
    else
    {
      session.setMode(SessionMode::Ensaio);
      statusBar.setText(cuedeck::u8s(u8"Ensaio — edição e testes activos."),
                        juce::dontSendNotification);
    }
    refreshAll();
  };

  transportBar.onGo = [this]
  {
    onGo();
    failoverTransport.mirrorCommand("go");
  };
  transportBar.onPause = [this] { onPause(); };
  transportBar.onStop = [this]
  {
    onStop();
    failoverTransport.mirrorCommand("stop");
  };
  transportBar.onPanic = [this]
  {
    onPanic();
    failoverTransport.mirrorCommand("panic");
  };
  transportBar.onCorrectLastGo = [this] { onCorrectLastGo(); };
  transportBar.onPauseInstance = [this](const juce::String& instanceId)
  {
    session.engine().pauseResumeVoiceInstance(instanceId);
  };
  transportBar.onStopInstance = [this](const juce::String& instanceId)
  {
    session.engine().stopVoiceInstance(instanceId);
  };
  transportBar.onInstanceGain = [this](const juce::String& instanceId, double db)
  {
    session.engine().setLiveVoiceGainDb(instanceId, db);
  };
  transportBar.onScrollToOffscreenCue = [this]
  {
    cuesView.scrollToPlayingCueKeepStandby();
  };

  topBar.onStopwatchPauseToggle = [this]
  {
    session.toggleShowStopwatchPause();
    topBar.setShowStopwatch(session.showStopwatchText(), session.isShowStopwatchStarted());
  };
  topBar.onStopwatchReset = [this]
  {
    session.resetShowStopwatch();
    topBar.setShowStopwatch({}, false);
  };

  wireLibraryPanel(cueLibrary);
  wireLibraryPanel(libraryView.panel);
  cuesView.onRenameCue = [this](int index)
  {
    const auto& cues = session.store().getProject().cues;
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo || ! juce::isPositiveAndBelow(index, (int) cues.size())) return;
    const auto cue = cues[(size_t) index];
    auto* dialog = new juce::AlertWindow("Renomear cue", "Nome", juce::MessageBoxIconType::NoIcon);
    dialog->addTextEditor("name", cue.name);
    dialog->addButton(cuedeck::u8s(u8"Guardar"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    dialog->addButton("Cancelar", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    dialog->enterModalState(true, juce::ModalCallbackFunction::create(
      [safe = juce::Component::SafePointer<MainComponent>(this), dialog, id = cue.id](int result)
      {
        if (safe == nullptr || result != 1 || safe->session.mode() == cuedeck::app::SessionMode::Espetaculo) return;
        safe->session.store().renameCue(id, dialog->getTextEditorContents("name"));
        safe->session.cues().setCues(safe->session.store().getProject().cues);
        safe->session.cues().selectById(id);
        safe->refreshAll();
      }), true);
  };
  // Play ≠ GO: toca a cue da linha sem armar standby nem AutoFollow.
  cuesView.onPlayCue = [this](int index)
  {
    const auto& cues = session.store().getProject().cues;
    if (! juce::isPositiveAndBelow(index, (int) cues.size()))
      return;
    juce::String error;
    if (! session.dispatcher().playCueIndependent(cues[(size_t) index].id, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    refreshAll();
  };
  cuesView.onPauseCue = [this](int index)
  {
    const auto& cues = session.store().getProject().cues;
    if (juce::isPositiveAndBelow(index, (int) cues.size())) session.engine().pauseResumeCue(cues[(size_t) index].id);
    refreshAll();
  };
  cuesView.onStopCue = [this](int index)
  {
    const auto& cues = session.store().getProject().cues;
    if (juce::isPositiveAndBelow(index, (int) cues.size())) session.dispatcher().stopCue(cues[(size_t) index].id);
    refreshAll();
  };
  cuesView.onToggleLoop = [this](int index)
  {
    auto& cues = session.store().getProjectMutable().cues;
    if (! juce::isPositiveAndBelow(index, (int) cues.size())) return;
    const auto cue = cues[(size_t) index];
    bool loop = ! cue.loop;
    for (const auto& voice : session.engine().getVoiceSnapshots())
      if (voice.cueId == cue.id) { loop = ! voice.loop; break; }
    session.engine().setCueLoop(cue.id, loop);
    if (session.mode() != cuedeck::app::SessionMode::Espetaculo)
    {
      cues[(size_t) index].loop = loop;
      session.store().markDirty();
      session.cues().setCues(cues);
      session.cues().selectById(cue.id);
    }
    refreshAll();
  };
  cueInspector.onSendsChanged = [this](const juce::String& id, const std::vector<cuedeck::persistence::BusSend>& sends)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo) return;
    for (auto& cue : session.store().getProjectMutable().cues)
      if (cue.id == id) { cue.busSends = sends; session.store().markDirty(); break; }
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(id);
    session.engine().setLiveCueSends(id, sends);
  };
  cuesView.onAssignMedia = [this](int index)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se atribui ficheiro a cues."),
                        juce::dontSendNotification);
      return;
    }
    session.cues().selectByIndex(index);
    refreshAll();
    onImportCueMedia();
  };
  cuesView.onAssignLibraryPath = [this](int index, const juce::String& relativePath)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se atribui ficheiro a cues."),
                        juce::dontSendNotification);
      return;
    }
    if (index < 0)
      return;
    statusBar.setText(cuedeck::u8s(u8"A atribuir media da biblioteca…"),
                      juce::dontSendNotification);
    session.cues().selectByIndex(index);
    applyLibraryMediaPath(relativePath);
  };
  cuesView.onCreateCueFromLibraryPath = [this](int insertAt, const juce::String& mediaPath)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se criam cues."),
                        juce::dontSendNotification);
      return;
    }
    juce::String error;
    const auto id = session.insertBlankAudioCueAt(insertAt, error);
    if (id.isEmpty())
    {
      refreshAll();
      statusBar.setText(error.isNotEmpty() ? error
                                           : cuedeck::u8s(u8"Não foi possível criar uma cue Áudio."),
                        juce::dontSendNotification);
      return;
    }
    statusBar.setText(cuedeck::u8s(u8"Nova cue a partir da biblioteca…"),
                      juce::dontSendNotification);
    applyLibraryMediaPath(mediaPath);
  };
  cuesView.onAssignExternalFile = [this](int index, const juce::String& absolutePath)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se atribui ficheiro a cues."),
                        juce::dontSendNotification);
      return;
    }
    if (index < 0)
      return;
    statusBar.setText(cuedeck::u8s(u8"A importar ficheiro do Explorador…"),
                      juce::dontSendNotification);
    session.cues().selectByIndex(index);
    applyLibraryMediaPath(absolutePath);
  };
  routingView.onApplyOutput = [this](const juce::String& id, const juce::String& name,
                                    const juce::String& endpoint, const juce::String& device, int left, int right)
  {
    juce::String error;
    const bool applied = session.configureOutput(id, name, endpoint, device, left, right, error);
    refreshAll();
    statusBar.setText(applied ? cuedeck::u8s(u8"Saída atualizada.") : error, juce::dontSendNotification);
  };

  mixerView.onAddEffect = [this](const juce::String& busId, const juce::String& path, const juce::String& name)
  {
    juce::String error;
    const bool added = session.addOutputEffect(busId, path, name, error);
    refreshAll();
    statusBar.setText(added ? effectChainStatus(busId) : error, juce::dontSendNotification);
  };
  mixerView.onOpenEffect = [this](const juce::String& busId, int effectIndex)
  {
    juce::String error;
    const bool opened = session.engine().showBusPluginEditor(busId, effectIndex, error);
    if (opened)
      cuedeck::diagnostics::DebugTrace::log(
        cuedeck::diagnostics::DebugCategory::UI,
        cuedeck::u8s(u8"Editor aberto com sucesso (master ") + busId
          + cuedeck::u8s(u8", slot ") + juce::String(effectIndex + 1) + ").");
    else
      cuedeck::diagnostics::DebugTrace::log(
        cuedeck::diagnostics::DebugCategory::UI,
        cuedeck::u8s(u8"Abrir editor: falha — ")
          + (error.isNotEmpty() ? error : cuedeck::u8s(u8"motivo desconhecido.")));
    statusBar.setText(opened ? cuedeck::u8s(u8"Editor do efeito aberto.") : error, juce::dontSendNotification);
  };
  mixerView.onRemoveEffect = [this](const juce::String& busId, int effectIndex)
  {
    juce::String error;
    const bool removed = session.removeOutputEffect(busId, effectIndex, error);
    refreshAll();
    statusBar.setText(removed ? cuedeck::u8s(u8"Efeito removido. ") + effectChainStatus(busId) : error,
                      juce::dontSendNotification);
  };
  mixerView.onBypassEffect = [this](const juce::String& busId, int effectIndex, bool enabled)
  {
    juce::String error;
    const bool ok = session.setOutputEffectEnabled(busId, effectIndex, enabled, error);
    refreshAll();
    statusBar.setText(ok
                        ? (enabled ? cuedeck::u8s(u8"Efeito activo. ") : cuedeck::u8s(u8"Efeito em bypass. "))
                            + effectChainStatus(busId)
                        : error,
                      juce::dontSendNotification);
  };
  mixerView.onMoveEffect = [this](const juce::String& busId, int effectIndex, int delta)
  {
    juce::String error;
    const bool ok = session.moveOutputEffect(busId, effectIndex, delta, error);
    refreshAll();
    statusBar.setText(ok ? cuedeck::u8s(u8"Cadeia de efeitos reordenada. ") + effectChainStatus(busId) : error,
                      juce::dontSendNotification);
  };

  cuesView.onCueSelected = [this](int row)
  {
    session.cues().selectByIndex(row);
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
    if (! session.store().updateCueDuration(cueId, durationSec))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
  cuesView.onMoveCueToIndex = [this](int cueIndex, int insertIndex)
  {
    if (cueIndex < 0 || cueIndex >= (int) session.store().getProject().cues.size())
      return;
    pushProjectUndo();
    const auto cueId = session.store().getProject().cues[(size_t) cueIndex].id;
    juce::String error;
    if (! session.moveCueToIndex(cueId, insertIndex, error))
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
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
    pushProjectUndo();
    if (! session.store().updateCueMediaPath(cueId, mediaPath))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onGainFadeGestureBegin = [this](const juce::String&)
  {
    // Um snapshot de undo por gesto (não a cada tick do slider).
    if (session.mode() != cuedeck::app::SessionMode::Espetaculo)
      pushProjectUndo();
  };
  cueInspector.onGainFadeChanged = [this](const juce::String& cueId, double gain, double fade)
  {
    // Em Espetáculo o ganho ao vivo continua; a definição gravada não muda.
    if (session.mode() != cuedeck::app::SessionMode::Espetaculo)
    {
      session.store().updateSelectedCueGainFade(cueId, gain, fade);
      // Manter a cópia do scheduler alinhada com o store — senão o timer
      // refreshAll → setCue(sel) reverte o slider para o ganho antigo.
      session.cues().setCues(session.store().getProject().cues);
      session.cues().selectById(cueId);
    }
    double offset = 0.0;
    for (const auto& c : session.store().getProject().cues)
      if (c.id == cueId) { offset = c.normalizeOffsetDb; break; }
    // Trim do utilizador + offset de normalização (não se anulam).
    session.engine().setLiveCueGainDb(cueId, gain + offset);
  };
  cueInspector.onClearNormalizeOffset = [this](const juce::String& cueId)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    pushProjectUndo();
    if (! session.store().clearCueNormalizeOffset(cueId))
      return;
    double gain = 0.0;
    for (const auto& c : session.store().getProject().cues)
      if (c.id == cueId) { gain = c.gainDb; break; }
    session.engine().setLiveCueGainDb(cueId, gain);
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
    cueInspector.setAnalyseStatus(cuedeck::u8s(u8"Normalização removida"), false);
    statusBar.setText(cuedeck::u8s(u8"Trim de normalização desfeito."), juce::dontSendNotification);
  };
  cueInspector.onFileDropped = [this](const juce::File& file)
  {
    juce::String error;
    session.assignFileToSelectedCue(file, error);
    refreshAll();
    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
  };
  cueInspector.onRegionChanged = [this](const juce::String& cueId,
                                        double startSec,
                                        double endSec,
                                        double fadeInSec,
                                        double fadeOutSec,
                                        bool loop,
                                        const juce::String& transition,
                                        double entryDelaySec)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se altera a região das cues."),
                        juce::dontSendNotification);
      return;
    }
    pushProjectUndo();
    if (! session.store().updateCueRegion(cueId, startSec, endSec,
                                          fadeInSec, fadeOutSec, loop, transition,
                                          entryDelaySec))
      return;

    // setCues repõe a selecção na primeira linha; volta ao cue editado.
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onStopPreviousOnGoChanged = [this](const juce::String& cueId, bool stopPrevious)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se alteram parâmetros de cue."),
                        juce::dontSendNotification);
      return;
    }
    pushProjectUndo();
    if (! session.store().updateCueStopPreviousOnGo(cueId, stopPrevious))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };
  cueInspector.onEditAudio = [this] { openAudioEditorForSelection(); };
  cueInspector.onAnalyseLoudness = [this] { analyseSelectedCueLoudness(); };
  cueInspector.onAddRehearsalMark = [this](const juce::String& cueId,
                                          const juce::String& name,
                                          double timeSec)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    pushProjectUndo();
    for (auto& c : session.store().getProjectMutable().cues)
    {
      if (c.id != cueId)
        continue;
      cuedeck::persistence::RehearsalMark m;
      m.id = juce::Uuid().toDashedString();
      m.name = name;
      m.timeSec = timeSec;
      c.rehearsalMarks.push_back(std::move(m));
      session.store().markDirty();
      break;
    }
    refreshAll();
  };
  cueInspector.onRehearseFromMark = [this](const juce::String& cueId, double timeSec)
  {
    session.dispatcher().setRehearsalStartOverride(cueId, timeSec);
    statusBar.setText(cuedeck::u8s(u8"Ensaio: próximo Play/GO parte aos ")
                        + cuedeck::ui::formatDurationClock(timeSec),
                      juce::dontSendNotification);
  };
  cueInspector.onCueEqBypassChanged = [this](const juce::String& cueId, bool bypassAll)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    pushProjectUndo();
    for (auto& c : session.store().getProjectMutable().cues)
    {
      if (c.id != cueId)
        continue;
      for (auto& p : c.pluginChain.plugins)
        p.enabled = ! bypassAll;
      session.store().markDirty();
      break;
    }
    refreshAll();
  };
  cueInspector.onEnabledChanged = [this](const juce::String& cueId, bool enabled)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se alteram parâmetros de cue."),
                        juce::dontSendNotification);
      return;
    }
    pushProjectUndo();
    if (! session.store().updateCueEnabled(cueId, enabled))
      return;
    session.cues().setCues(session.store().getProject().cues);
    session.cues().selectById(cueId);
    refreshAll();
  };

  cueInspector.onLibraryPathDropped = [this](const juce::String& path) { applyLibraryMediaPath(path); };
  cueInspector.onRequestAssignMedia = [this] { openLibraryAndAssignMedia(); };

  mixerToggle.onClick = [this]
  {
    cuesMixerOpen = ! cuesMixerOpen;
    styleMixerToggle();
    resized();
  };

  padsView.onPadTriggered = [this](const cuedeck::cues::PadDefinition& pad)
  {
    juce::String error;
    if (! session.triggerPad(pad.number, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    lastHighlightedPad = pad.number;
    refreshAll();
  };

  padsView.onPadReleased = [this](const cuedeck::cues::PadDefinition& pad)
  {
    session.releasePad(pad.number);
    refreshAll();
  };

  padsView.onPageChanged = [this](int page)
  {
    session.pads().setPage(page);
    refreshAll();
  };

  padsView.onAssignLibraryPath = [this](int padNumber, const juce::String& path)
  {
    juce::String error;
    if (! session.assignLibraryPathToPad(padNumber, path, error))
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  padsView.onImportFileForPad = [this](int padNumber)
  {
    juce::String error;
    if (! session.importAudioForPad(padNumber, error))
      statusBar.setText(error.isNotEmpty() ? error : session.lastStatus(),
                        juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    lastHighlightedPad = padNumber;
    refreshAll();
  };
  padsView.onClearPadMedia = [this](int padNumber)
  {
    juce::String error;
    if (! session.clearPadMedia(padNumber, error))
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  padsView.onPadModeChanged = [this](int padNumber, cuedeck::cues::PadMode mode)
  {
    juce::String error;
    if (! session.updatePadMode(padNumber, mode, error))
      statusBar.setText(error, juce::dontSendNotification);
    refreshAll();
  };
  padsView.onPadLoopChanged = [this](int padNumber, bool loop)
  {
    juce::String error;
    if (! session.updatePadLoop(padNumber, loop, error))
      statusBar.setText(error, juce::dontSendNotification);
    refreshAll();
  };
  padsView.onPadNameChanged = [this](int padNumber, const juce::String& name)
  {
    juce::String error;
    if (! session.updatePadName(padNumber, name, error))
      statusBar.setText(error, juce::dontSendNotification);
    refreshAll();
  };
  padsView.onPadGainChanged = [this](int padNumber, double gainDb)
  {
    juce::String error;
    if (! session.updatePadGainDb(padNumber, gainDb, error))
      statusBar.setText(error, juce::dontSendNotification);
    // Sem refreshAll completo a cada tick do slider — só persiste.
  };
  padsView.onRequestAssignFromLibrarySelection = [this](int padNumber)
  {
    lastHighlightedPad = padNumber;
    padsView.selectPadForConfig(padNumber);
    auto path = cueLibrary.getSelectedRelativePath();
    if (path.isEmpty())
      path = libraryView.panel.getSelectedRelativePath();
    if (path.isEmpty())
    {
      statusBar.setText(cuedeck::u8s(
                          u8"Seleccione um ficheiro na Biblioteca (ou arraste-o para o pad)."),
                        juce::dontSendNotification);
      return;
    }
    juce::String error;
    if (! session.assignLibraryPathToPad(padNumber, path, error))
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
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
  mixerView.onLimiterChanged = [this](const juce::String& busId, bool enabled, double ceilingDb)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      return;
    auto& buses = session.store().getProjectMutable().buses;
    for (auto& b : buses)
    {
      if (b.id != busId)
        continue;
      b.masterLimiterEnabled = enabled;
      b.masterLimiterCeilingDb = ceilingDb;
      // Garantir insert ZL no fim da cadeia quando activo (além do teto pós-fader).
      constexpr const char* kZlLim = "cuedeck://builtin/zl-limiter";
      bool hasLim = false;
      for (const auto& p : b.pluginChain.plugins)
        if (p.pluginIdentifier == kZlLim || p.id == kZlLim)
          hasLim = true;
      if (enabled && ! hasLim)
      {
        cuedeck::persistence::PluginDefinition lim;
        lim.id = juce::Uuid().toDashedString();
        lim.name = "ZL Limiter";
        lim.pluginIdentifier = kZlLim;
        lim.enabled = true;
        b.pluginChain.plugins.push_back(std::move(lim));
      }
      break;
    }
    session.store().markDirty();
    session.engine().setBuses(buses);
    refreshAll();
  };
  mixerView.onResetLoudness = [this](const juce::String& busId)
  {
    session.engine().resetBusLoudness(busId);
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
    session.store().getProjectMutable().deviceSlots = settingsView.getDraftDeviceSlots();
    session.store().markDirty();
    juce::String error;
    session.applyAudioSettings(sr, buf, error);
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
  settingsView.onDraftCommit = [this] { scheduleSettingsCommit(); };
  settingsView.onRemoteControlEnabledChanged = [this](bool enabled)
  {
    session.preferences().setRemoteControlEnabled(enabled);
    juce::String error;
    if (enabled)
    {
      if (! session.startRemoteControl(session.remoteControlBindAddress(), error) && error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      else
        flashSavedStatus();
    }
    else
    {
      session.stopRemoteControl();
      flashSavedStatus();
    }
    // QR/URL só actualizam no heavy refresh do separador Remoto.
    refreshSettingsHeavy("remoto");
    refreshAll();
  };
  settingsView.onRemoteControlBindAddressChanged = [this](const juce::String& address)
  {
    juce::String error;
    if (! session.setRemoteControlBindAddress(address, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      flashSavedStatus();
    refreshSettingsHeavy("remoto");
    refreshAll();
  };
  settingsView.onRemoteControlRegenerateToken = [this]
  {
    session.regenerateRemoteControlAccessToken();
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshSettingsHeavy("remoto");
    refreshAll();
  };
  settingsView.onRemoteControlBlockClient = [this](const juce::String& ip)
  {
    session.blockRemoteClient(ip);
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshSettingsHeavy("remoto");
    refreshAll();
  };
  settingsView.onFailoverApply = [this](const juce::String& role, const juce::String& host, int port)
  {
    failoverTransport.stop();
    using cuedeck::remote::FailoverRole;
    FailoverRole r = FailoverRole::Off;
    if (role == "principal")
      r = FailoverRole::Principal;
    else if (role == "reserva")
      r = FailoverRole::Reserva;
    failoverTransport.setRole(r);
    failoverTransport.setPeerHost(host);
    failoverTransport.setListenPort(port);
    failoverTransport.setProjectHash(session.store().getProject().name + "|"
                                     + juce::String((int) session.store().getProject().cues.size()));
    failoverTransport.onMirroredCommand = [this](const juce::String& cmd, const juce::var&)
    {
      if (cmd == "go")
        onGo();
      else if (cmd == "stop")
        onStop();
      else if (cmd == "panic")
        onPanic();
    };
    failoverTransport.onConnectionChanged = [this]
    {
      settingsView.setFailoverStatus(failoverTransport.statusText());
    };
    if (r != FailoverRole::Off)
      failoverTransport.start();
    settingsView.setFailoverStatus(failoverTransport.statusText());
  };
  settingsView.onFailoverTakeover = [this]
  {
    failoverTransport.requestTakeover();
    settingsView.setFailoverStatus(failoverTransport.statusText());
  };
  settingsView.onRemoteControlUnblockClient = [this](const juce::String& ip)
  {
    session.unblockRemoteClient(ip);
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshSettingsHeavy("remoto");
    refreshAll();
  };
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
  settingsView.onTestToneChanged = [this](bool start, const juce::String& kindSpec,
                                          double gainDb, double frequencyHz)
  {
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    {
      session.engine().stopTestTone();
      settingsView.setTestToneStatus(false, false);
      return;
    }
    if (! start)
    {
      session.engine().stopTestTone();
      settingsView.setTestToneStatus(false, true);
      return;
    }
    auto kind = kindSpec.upToFirstOccurrenceOf("|", false, false);
    auto channel = kindSpec.fromFirstOccurrenceOf("|", false, false);
    if (kind.equalsIgnoreCase("pink"))
      testTone.setKind(cuedeck::audio::TestToneKind::Pink);
    else if (kind.equalsIgnoreCase("white"))
      testTone.setKind(cuedeck::audio::TestToneKind::White);
    else if (kind.equalsIgnoreCase("soundcheck") || kind.equalsIgnoreCase("msgL")
             || kind.equalsIgnoreCase("msgR"))
      testTone.setKind(cuedeck::audio::TestToneKind::Soundcheck);
    else
      testTone.setKind(cuedeck::audio::TestToneKind::Sine);
    // Soundcheck ignora o mask: L e R vão em sequência no gerador.
    if (testTone.kind() == cuedeck::audio::TestToneKind::Soundcheck)
      testTone.setChannelMask(cuedeck::audio::TestToneChannelMask::Both);
    else if (channel.equalsIgnoreCase("left"))
      testTone.setChannelMask(cuedeck::audio::TestToneChannelMask::Left);
    else if (channel.equalsIgnoreCase("right"))
      testTone.setChannelMask(cuedeck::audio::TestToneChannelMask::Right);
    else
      testTone.setChannelMask(cuedeck::audio::TestToneChannelMask::Both);
    testTone.setGainDb(gainDb);
    testTone.setFrequencyHz(frequencyHz > 0.0 ? frequencyHz : 1000.0);
    testTone.prepare((double) juce::jmax(1, session.engine().sampleRate()),
                     juce::jmax(64, session.engine().bufferSize()));
    testTone.loadSoundcheckAssets(cuedeck::app::Localization::instance().getLanguage());
    session.engine().setTestToneGenerator(&testTone);
    testTone.setEnabled(true);
    settingsView.setTestToneStatus(true, true, testTone.statusLabel());
  };
  settingsView.onTestToneFrequencyChanged = [this](double frequencyHz)
  {
    testTone.setFrequencyHz(frequencyHz);
    if (testTone.isEnabled()
        && testTone.kind() == cuedeck::audio::TestToneKind::Sine)
      settingsView.setTestToneStatus(true, true, testTone.statusLabel());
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
  settingsView.onProductionPageMessageChanged = [this](const juce::String& text)
  {
    session.preferences().setProductionPageMessage(text);
    session.bumpProductionPrefsRevision();
    flashSavedStatus();
  };
  settingsView.onProductionEndingWarnTextChanged = [this](const juce::String& text)
  {
    session.preferences().setProductionEndingWarnText(text);
    session.bumpProductionPrefsRevision();
    flashSavedStatus();
  };
  settingsView.onCueDefaultsChanged = [this](const juce::String& transition, double fadeInSec,
                                             double fadeOutSec, double gainDb, bool loop)
  {
    auto& prefs = session.preferences();
    prefs.setDefaultCueTransition(transition);
    prefs.setDefaultCueFadeInSec(fadeInSec);
    prefs.setDefaultCueFadeOutSec(fadeOutSec);
    prefs.setDefaultCueGainDb(gainDb);
    prefs.setDefaultCueLoop(loop);
    flashSavedStatus();
  };
  settingsView.onAutoSaveEnabledChanged = [this](bool enabled)
  {
    session.setAutoSaveEnabled(enabled);
    flashSavedStatus();
  };
  settingsView.onMediaIngestModeChanged = [this](const juce::String& mode)
  {
    session.setMediaIngestMode(mode);
    flashSavedStatus();
  };
  settingsView.onAutoSaveIntervalChanged = [this](int minutes)
  {
    session.setAutoSaveIntervalMinutes(minutes);
    flashSavedStatus();
  };
  settingsView.onSectionColourChanged = [this](const juce::String& key, const juce::String& hex)
  {
    session.preferences().setSectionColour(key, hex);
    flashSavedStatus();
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
  settingsView.onUiLanguageChanged = [this](const juce::String& code)
  {
    if (! cuedeck::app::Localization::instance().setLanguage(code))
      return;
    session.preferences().setUiLanguage(code);
    testTone.loadSoundcheckAssets(code); // voz sempre en-US left/right
    if (testTone.isEnabled() && testTone.kind() == cuedeck::audio::TestToneKind::Soundcheck)
    {
      testTone.setEnabled(true);
      settingsView.setTestToneStatus(true, true, testTone.statusLabel());
    }
    applyUiLanguage();
  };
  settingsView.setUiLanguage(session.preferences().uiLanguage);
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
  menuBar.setBounds(area.removeFromTop(28));
  transportBar.setBounds(area.removeFromBottom(118));
  statusBar.setBounds(area.removeFromBottom(24).reduced(18, 0));
  {
    // Toast centrado por cima do conteúdo (visível em Definições).
    const int toastW = juce::jmin(420, juce::jmax(260, getWidth() / 2));
    const int toastH = 40;
    savedToast.setBounds((getWidth() - toastW) / 2, topBar.getBottom() + menuBar.getHeight() + 16,
                         toastW, toastH);
  }
  masterLabel.setVisible(false);
  masterSlider.setVisible(false);
  if (auto* rearm = rearmButton(*this))
  {
    rearm->setBounds(getWidth() - 118, 14, 100, 28);
    rearm->toFront(false);
  }
  if (savedToast.isVisible())
    savedToast.toFront(false);
  sideNav.setBounds(area.removeFromLeft(136));
  for (auto* toggle : { &libraryToggle, &inspectorToggle, &mixerToggle, &playbackToggle }) toggle->setVisible(false);
  if (session.currentView() == cuedeck::app::AppView::Cues)
    layoutCuesWorkspace(area);
  else if (session.currentView() == cuedeck::app::AppView::Pads)
    layoutPadsWorkspace(area);
  else
  {
    cueLibrary.setVisible(false);
    cueInspector.setVisible(false);
    cueInspectorViewport.setVisible(false);
    for (juce::Component* component : std::array<juce::Component*, 5>{ &playbackTitle, &playbackViewport, &libraryDivider, &inspectorDivider, &mixerDivider }) component->setVisible(false);
    if (activeCentre != nullptr) activeCentre->setBounds(area.reduced(12));
  }

  if (startupWelcomeVisible)
  {
    startupWelcome.setBounds(getLocalBounds());
    startupWelcome.toFront(false);
  }
}

void MainComponent::layoutCuesWorkspace(juce::Rectangle<int> area)
{
  cueLibrary.setVisible(libraryOpen);
  cueInspector.setVisible(inspectorOpen);
  cueInspectorViewport.setVisible(inspectorOpen);
  playbackToggle.setVisible(false);
  playbackTitle.setVisible(playbackOpen);
  playbackViewport.setVisible(playbackOpen);
  libraryToggle.setVisible(false);
  inspectorToggle.setVisible(false);
  libraryDivider.setVisible(libraryOpen);
  inspectorDivider.setVisible(inspectorOpen);
  mixerDivider.setVisible(cuesMixerOpen);
  mixerToggle.setVisible(false);
  cuesView.setVisible(true);
  padsView.setVisible(false);

  if (cuesMixerOpen)
  {
    constexpr int minColumns = 180;
    int dock = mixerHeight;
    if (area.getHeight() - dock < minColumns)
      dock = juce::jmax(120, area.getHeight() - minColumns);
    dock = juce::jlimit(0, juce::jmax(0, area.getHeight()), dock);
    mixerView.setVisible(true);
    mixerView.setBounds(area.removeFromBottom(dock).reduced(8, 4));
    mixerDivider.setBounds(area.removeFromBottom(6));
  }
  else
  {
    mixerView.setVisible(false);
  }

  // Ecrã estreito: biblioteca por cima (empilhar) para não esmagar a lista de cues.
  constexpr int kStackWidth = 960;
  const bool stackLibrary = libraryOpen && area.getWidth() < kStackWidth;
  if (libraryOpen)
  {
    if (stackLibrary)
    {
      libraryDivider.vertical = false;
      libraryDivider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
      const int maxH = juce::jmax(120, area.getHeight() / 2);
      const int dockH = juce::jlimit(120, maxH, libraryHeight);
      cueLibrary.setBounds(area.removeFromTop(dockH));
      libraryDivider.setBounds(area.removeFromTop(6));
    }
    else
    {
      libraryDivider.vertical = true;
      libraryDivider.setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
      const int minCentre = inspectorOpen ? 280 : 360;
      const int maxLib = juce::jmax(160, area.getWidth() - minCentre - (inspectorOpen ? 220 : 0) - 12);
      const int libW = juce::jlimit(160, maxLib, libraryWidth);
      cueLibrary.setBounds(area.removeFromLeft(libW));
      libraryDivider.setBounds(area.removeFromLeft(6));
    }
  }

  if (playbackOpen)
  {
    auto playback = area.removeFromBottom(juce::jmin(132, juce::jmax(80, area.getHeight() / 3)));
    playbackTitle.setBounds(playback.removeFromTop(24));
    playbackViewport.setBounds(playback);
  }

  juce::Rectangle<int> inspectorBounds;
  if (inspectorOpen)
  {
    // Se ainda houver largura, inspetor à direita; senão empilha por baixo.
    const bool stackInspector = area.getWidth() < 640;
    if (stackInspector)
    {
      inspectorDivider.vertical = false;
      inspectorDivider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
      const int maxH = juce::jmax(140, area.getHeight() / 2);
      const int dockH = juce::jlimit(140, maxH, inspectorWidth); // reutiliza preferência como altura
      inspectorBounds = area.removeFromBottom(dockH);
      inspectorDivider.setBounds(area.removeFromBottom(6));
    }
    else
    {
      inspectorDivider.vertical = true;
      inspectorDivider.setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
      const int maxIns = juce::jmax(200, area.getWidth() - 280 - 6);
      const int inspectorW = juce::jlimit(200, maxIns, inspectorWidth);
      inspectorBounds = area.removeFromRight(inspectorW);
      inspectorDivider.setBounds(area.removeFromRight(6));
    }
    cueInspectorViewport.setBounds(inspectorBounds);
  }

  if (inspectorOpen && ! inspectorBounds.isEmpty())
  {
    const int contentH = cueInspector.preferredContentHeight();
    const int viewH = juce::jmax(1, cueInspectorViewport.getHeight());
    const bool needsScroll = contentH > viewH;
    const int scrollW = needsScroll ? cueInspectorViewport.getScrollBarThickness() : 0;
    const int innerW = juce::jmax(1, inspectorBounds.getWidth() - scrollW);
    const int innerH = juce::jmax(viewH, contentH);
    if (cueInspector.getWidth() != innerW || cueInspector.getHeight() != innerH)
      cueInspector.setSize(innerW, innerH);
  }

  cuesView.setBounds(area);
  libraryDivider.toFront(false);
  inspectorDivider.toFront(false);
  if (cuesMixerOpen)
    mixerDivider.toFront(false);
}

void MainComponent::layoutPadsWorkspace(juce::Rectangle<int> area)
{
  // Inspetor / mixer / «Em reprodução» da vista de cues não aplicam aqui.
  cueInspector.setVisible(false);
  cueInspectorViewport.setVisible(false);
  playbackTitle.setVisible(false);
  playbackViewport.setVisible(false);
  inspectorDivider.setVisible(false);
  mixerDivider.setVisible(false);
  mixerToggle.setVisible(false);
  inspectorToggle.setVisible(false);
  playbackToggle.setVisible(false);
  libraryToggle.setVisible(false);
  cuesView.setVisible(false);
  mixerView.setVisible(false);

  // Em Pads a biblioteca é o caminho principal de atribuição — toggle sempre visível.
  libraryToggle.setVisible(true);
  cueLibrary.setVisible(libraryOpen);
  libraryDivider.setVisible(libraryOpen);
  padsView.setVisible(true);

  if (! libraryOpen)
  {
    padsView.setBounds(area.reduced(6));
    return;
  }

  constexpr int kStackWidth = 900;
  const bool stackLibrary = area.getWidth() < kStackWidth;
  if (stackLibrary)
  {
    libraryDivider.vertical = false;
    libraryDivider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    // Reservar espaço para a grelha de pads (≥~55% da altura).
    const int maxH = juce::jmax(100, (int) (area.getHeight() * 0.38));
    const int dockH = juce::jlimit(100, maxH, juce::jmin(libraryHeight, maxH));
    cueLibrary.setBounds(area.removeFromTop(dockH));
    libraryDivider.setBounds(area.removeFromTop(6));
  }
  else
  {
    libraryDivider.vertical = true;
    libraryDivider.setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    constexpr int minPads = 320;
    const int maxLib = juce::jmax(160, area.getWidth() - minPads - 6);
    const int libW = juce::jlimit(160, maxLib, libraryWidth);
    cueLibrary.setBounds(area.removeFromLeft(libW));
    libraryDivider.setBounds(area.removeFromLeft(6));
  }

  padsView.setBounds(area.reduced(6));
  libraryDivider.toFront(false);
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
  if (view == cuedeck::app::AppView::Routing)
  {
    session.setView(cuedeck::app::AppView::Settings);
    sideNav.setCurrentView(cuedeck::app::AppView::Settings);
    const bool cues = false;
    cuesView.setVisible(cues);
    cueLibrary.setVisible(cues);
    cueInspector.setVisible(cues);
    cueInspectorViewport.setVisible(cues);
    mixerToggle.setVisible(cues);
    padsView.setVisible(false);
    mixerView.setVisible(false);
    libraryView.setVisible(false);
    settingsView.setVisible(true);
    activeCentre = &settingsView;
    settingsView.openAudioSection(true);
    resized();
    // refreshAll leve já; Áudio pede heavy via onRequestHeavyRefresh.
    refreshAll();
    return;
  }

  session.setView(view);
  sideNav.setCurrentView(view);

  const bool cues = view == cuedeck::app::AppView::Cues;
  const bool pads = view == cuedeck::app::AppView::Pads;
  cuesView.setVisible(cues);
  // Biblioteca lateral: Cues e Pads (drag / atribuição). Visibilidade fina em layout*.
  cueLibrary.setVisible((cues || pads) && libraryOpen);
  cueInspector.setVisible(cues && inspectorOpen);
  cueInspectorViewport.setVisible(cues && inspectorOpen);
  mixerToggle.setVisible(cues);
  padsView.setVisible(pads);
  mixerView.setVisible(view == cuedeck::app::AppView::Mixer);
  libraryView.setVisible(view == cuedeck::app::AppView::Biblioteca);
  settingsView.setVisible(view == cuedeck::app::AppView::Settings);

  // Na vista Pads a biblioteca tem de estar acessível para atribuição (drag/menu).
  if (pads && ! libraryOpen)
    libraryOpen = true;

  switch (view)
  {
    case cuedeck::app::AppView::Cues: activeCentre = &cuesView; break;
    case cuedeck::app::AppView::Pads: activeCentre = &padsView; break;
    case cuedeck::app::AppView::Mixer: activeCentre = &mixerView; break;
    case cuedeck::app::AppView::Routing: activeCentre = &settingsView; break;
    case cuedeck::app::AppView::Biblioteca: activeCentre = &libraryView; break;
    case cuedeck::app::AppView::Settings: activeCentre = &settingsView; break;
  }

  resized();
  // Só o essencial no clique; o timer (15 Hz) e refreshSettingsHeavy completam o resto.
  refreshAll();
}

void MainComponent::refreshSettingsHeavy(const juce::String& sectionId)
{
  const auto t0 = juce::Time::getMillisecondCounterHiRes();
  DBG("CueDeck SettingsHeavy start section=" << sectionId);

  if (sectionId == "audio" || sectionId == "midi")
  {
    // Rescan de dispositivos só quando o separador Áudio/MIDI o pede.
    const auto devices = session.engine().getAvailableDeviceNames(sectionId == "audio");
    settingsView.refresh(session.store().getProject().sampleRate,
                         session.store().getProject().bufferSize,
                         devices);

    juce::String satelliteSummary;
    int openSats = 0;
    for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    {
      if (i == session.engine().masterSlotIndex() || ! session.engine().isSlotOpen(i))
        continue;
      ++openSats;
      if (satelliteSummary.isNotEmpty())
        satelliteSummary += " | ";
      satelliteSummary += session.engine().slotStatus(i);
    }
    if (openSats == 0)
      satelliteSummary = cuedeck::u8s(u8"nenhum satélite aberto");
    settingsView.setSecondaryDeviceStatus(satelliteSummary);
  }

  if (sectionId == "midi" || sectionId == "audio")
  {
    const auto& project = session.store().getProject();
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

  if (sectionId == "audio")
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

  if (sectionId == "remoto")
  {
    juce::StringArray clientRows;
    for (const auto& client : session.remoteControlClients())
    {
      juce::String row = client.ip;
      if (client.blocked)
        row += cuedeck::u8s(u8" · bloqueado");
      else if (client.active)
        row += cuedeck::u8s(u8" · activo");
      else
        row += cuedeck::u8s(u8" · recente");
      clientRows.add(row);
    }
    settingsView.setRemoteControlStatus(session.isRemoteControlRunning(),
                                        session.remoteControlNetworkAddresses(),
                                        session.remoteControlBindAddress(),
                                        session.remoteControlUrl(),
                                        session.remoteControlStatusText(),
                                        session.remoteControlActiveClientCount(),
                                        clientRows,
                                        session.remoteControlQrImage(),
                                        session.productionViewUrl(),
                                        session.productionViewQrImage());
  }

  DBG("CueDeck SettingsHeavy done section=" << sectionId
      << " +" << juce::String(juce::Time::getMillisecondCounterHiRes() - t0, 1) << " ms");
}

void MainComponent::scheduleSettingsCommit()
{
  settingsCommitPending = true;
  settingsCommitRemainSec = 0.45;
}

void MainComponent::commitSettingsNow()
{
  settingsCommitPending = false;
  settingsCommitRemainSec = 0.0;
  if (settingsView.onApply)
    settingsView.onApply(settingsView.getDraftSampleRate(), settingsView.getDraftBufferSize());
  settingsView.clearDraftDirty();
  persistAndFlashSaved();
}

void MainComponent::scheduleProjectPersist()
{
  persistAndFlashSaved();
}

void MainComponent::persistAndFlashSaved()
{
  if (session.store().isDirty()
      && session.mode() != cuedeck::app::SessionMode::Espetaculo)
  {
    juce::String error;
    session.saveProject(error);
    if (error.isNotEmpty())
    {
      statusBar.setText(cuedeck::u8s(u8"Falha ao guardar: ") + error, juce::dontSendNotification);
      return;
    }
  }
  flashSavedStatus();
}

void MainComponent::flashSavedStatus()
{
  savedFlashRemainSec = 2.8;
  const auto msg = cuedeck::u8s(u8"Configuração guardada com sucesso");
  statusBar.setText(msg, juce::dontSendNotification);
  savedToast.setText(msg, juce::dontSendNotification);
  const int toastW = juce::jmin(420, juce::jmax(260, getWidth() / 2));
  const int toastY = topBar.getBottom() + menuBar.getHeight() + 16;
  savedToast.setBounds((getWidth() - toastW) / 2, toastY, toastW, 40);
  savedToast.setVisible(true);
  savedToast.toFront(false);
}

void MainComponent::timerCallback()
{
  constexpr double kTick = 1.0 / 15.0;
  session.tick(kTick);

  if (settingsCommitPending)
  {
    settingsCommitRemainSec -= kTick;
    if (settingsCommitRemainSec <= 0.0)
      commitSettingsNow();
  }

  if (savedFlashRemainSec > 0.0)
  {
    savedFlashRemainSec -= kTick;
    if (savedFlashRemainSec <= 0.0)
    {
      savedFlashRemainSec = 0.0;
      savedToast.setVisible(false);
    }
  }
  else if (savedToast.isVisible())
  {
    savedToast.setVisible(false);
  }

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
  topBar.setMode(session.mode() == cuedeck::app::SessionMode::Espetaculo ? 1 : 0);
  const auto& project = session.store().getProject();
  const auto voices = session.engine().getVoiceSnapshots();
  const auto meters = session.engine().getBusMeters();
  playbackPanel.setVoices(voices);
  playbackPanel.setSize(juce::jmax(1, playbackViewport.getWidth() - playbackViewport.getScrollBarThickness()),
                        juce::jmax(playbackViewport.getHeight(), (int) voices.size() * 96 + 12));

  {
    const auto fileName = session.demoProjectPath().getFileName();
    topBar.setProjectName(fileName.isNotEmpty()
                            ? (project.name + cuedeck::u8s(u8" · ") + fileName)
                            : project.name);
  }
  topBar.setSaved(! session.store().isDirty());
  if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
  {
    juce::String title = "CueDeck";
    if (project.name.trim().isNotEmpty())
      title += cuedeck::u8s(u8" — ") + project.name.trim();
    if (session.store().isDirty())
      title += " *";
    if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
      title += cuedeck::u8s(u8" · Espetáculo");
    window->setName(title);
  }
  {
    juce::String slotSummary = session.engine().deviceStatus();
    for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    {
      if (i == session.engine().masterSlotIndex())
        continue;
      if (! session.engine().isSlotOpen(i))
        continue;
      slotSummary += cuedeck::u8s(u8" · sat") + juce::String(i) + ": "
                     + session.engine().getSlotDeviceName(i);
    }
    topBar.setEngineInfo(juce::String(session.engine().sampleRate()) + cuedeck::u8s(u8" Hz · ")
                         + juce::String(session.engine().bufferSize()) + cuedeck::u8s(u8" · ")
                         + juce::String((int) project.cues.size()) + cuedeck::u8s(u8" cues · ")
                         + juce::String(session.engine().activeVoiceCount()) + cuedeck::u8s(u8"/")
                         + juce::String(cuedeck::audio::AudioEngine::kMaxVoices) + cuedeck::u8s(u8" · ")
                         + slotSummary);
  }
  topBar.setTimecode("LTC / MTC");
  topBar.setTimecodeMeta(session.timecode().frameRate(), session.timecode().isLocked());

  if (const auto* next = session.cues().standbyCue())
  {
    // Nº + tipo + nome — leitura rápida no GO (show).
    const auto typeLabel = [&]() -> juce::String
    {
      const auto t = next->type.trim();
      if (t.isEmpty() || t.equalsIgnoreCase("Audio") || t.equalsIgnoreCase(cuedeck::u8s(u8"Áudio")))
        return cuedeck::u8s(u8"Áudio");
      if (t.equalsIgnoreCase("Wait")) return "Espera";
      if (t.equalsIgnoreCase("Group")) return "Grupo";
      if (t.equalsIgnoreCase("Playlist")) return "Playlist";
      if (t.equalsIgnoreCase("Fade")) return "Fade";
      if (t.equalsIgnoreCase("Stop")) return "Parar tudo";
      if (t.equalsIgnoreCase("Pause")) return "Pausar tudo";
      if (t.equalsIgnoreCase("Resume")) return "Retomar tudo";
      if (t.equalsIgnoreCase("Snapshot") || t.equalsIgnoreCase("Recall")) return "Snapshot";
      if (t.equalsIgnoreCase("MidiSend")) return "MIDI";
      if (t.equalsIgnoreCase("Timecode")) return "TC";
      if (t.equalsIgnoreCase("Marker") || t.equalsIgnoreCase("Note")) return "Marcador";
      if (t.equalsIgnoreCase("OscSend")) return "OSC";
      return t;
    }();
    transportBar.setNextCueText(next->number + cuedeck::u8s(u8" · ") + typeLabel
                                + cuedeck::u8s(u8" — ") + next->name);
  }
  else
    transportBar.setNextCueText(cuedeck::u8s(u8"Sem cue preparada"));

  {
    cuedeck::ui::ShowWarnThresholds thr;
    transportBar.setWarnThresholds(thr);
  }
  transportBar.setNowPlaying(voices);
  {
    const auto waits = session.engine().getActiveWaits();
    if (! waits.empty())
    {
      juce::String label = waits.front().cueId;
      for (const auto& c : project.cues)
        if (c.id == waits.front().cueId) { label = c.number + cuedeck::u8s(u8" — ") + c.name; break; }
      transportBar.setAutoFollowText(
        cuedeck::u8s(u8"AUTO · ") + label + cuedeck::u8s(u8" em ")
          + cuedeck::ui::formatDurationClock(waits.front().remainingSec));
    }
    else if (const auto* st = session.cues().standbyCue())
      transportBar.setAutoFollowText(cuedeck::u8s(u8"Próxima GO · ") + st->number);
    else
      transportBar.setAutoFollowText({});
  }
  {
    juce::String offHint;
    const bool off = cuesView.hasOffscreenPlayingCue(offHint);
    transportBar.setOffscreenHint(offHint, off);
  }

  // Prefetch em silêncio (aquece disco/decode + read-ahead no GO).
  // Não há estado «Pronto/A preparar» na lista — o GO nunca bloqueou nisso
  // (igual à recomendação QLab: load só se houver latência medida).
  prefetchService.updateStandby(project.cues, session.cues().standbyIndex(), {});

  topBar.setShowLock(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  topBar.setAudioCpuHint(juce::String((juce::int64) session.engine().getAudioLockMissCount()));
  // Cronómetro: AppSession detecta qualquer GO aceite (UI/MIDI/remoto) via play generation.
  session.syncShowStopwatch();
  if (session.isShowStopwatchStarted())
    topBar.setShowStopwatch(session.showStopwatchText(), true);
  else
    topBar.setShowStopwatch({}, false);

  cuesView.setShowLiveHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  cuesView.setOutputBuses(project.buses);
  cuesView.refresh(project.cues, session.cues().selectedIndex(), voices);
  cuesView.setStandbyIndex(session.cues().standbyIndex());
  const auto libraryEntries = session.library().getEntries();
  cueLibrary.setEntries(libraryEntries);
  libraryView.panel.setEntries(libraryEntries);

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
  const bool showLocked = session.mode() == cuedeck::app::SessionMode::Espetaculo;
  cueLibrary.setShowLockedHint(showLocked);
  libraryView.panel.setShowLockedHint(showLocked);
  cueInspector.setCatalogue(project.cues);
  cueInspector.setOutputBuses(project.buses);
  cueInspector.setCandidateMember(groupCandidateId, candidateLabel);

  if (const auto* sel = session.cues().selectedCue())
  {
    // Inspetor: sempre a definição do ProjectStore (fonte de verdade).
    // A cópia do scheduler pode atrasar um tick e repor o slider de ganho.
    const cuedeck::persistence::CueDefinition* inspectorCue = sel;
    for (const auto& c : project.cues)
      if (c.id == sel->id) { inspectorCue = &c; break; }
    cueInspector.setCue(inspectorCue);
    bool playheadSet = false;
    for (const auto& voice : voices)
    {
      if (voice.cueId != sel->id || (! voice.playing && ! voice.paused))
        continue;
      // positionSec é relativo à região; a onda mostra o ficheiro completo.
      cueInspector.setPlayhead(sel->startSec + voice.positionSec, true);
      playheadSet = true;
      break;
    }
    if (! playheadSet)
      cueInspector.setPlayhead(-1.0, false);
  }
  else
  {
    cueInspector.setCue(nullptr);
    cueInspector.setPlayhead(-1.0, false);
  }

  if (cueInspectorViewport.isVisible() && cueInspector.getWidth() > 0)
  {
    const int inspectorH = juce::jmax(cueInspectorViewport.getHeight(),
                                       cueInspector.preferredContentHeight());
    if (inspectorH != cueInspector.getHeight())
      cueInspector.setSize(cueInspector.getWidth(), inspectorH);
  }

  padsView.setShowLiveHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  padsView.refresh(session.pads(), voices, lastHighlightedPad);
  mixerView.setLiveShowHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  mixerView.setEffectsLocked(session.mode() == cuedeck::app::SessionMode::Espetaculo);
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
      cuedeck::ui::refresh::syncSliderFromModel(masterSlider, paDb);
    }
  }
  routingView.setShowLockedHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  const auto outputDevices = session.engine().getAvailableDeviceNames();
  routingView.setDevices(outputDevices);
  {
    std::vector<cuedeck::ui::RoutingView::SlotHardwareInfo> slots;
    for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    {
      cuedeck::ui::RoutingView::SlotHardwareInfo info;
      info.id = cuedeck::persistence::deviceSlotId(i);
      info.isMaster = (i == session.engine().masterSlotIndex());
      info.open = session.engine().isSlotOpen(i);
      info.deviceName = session.engine().getSlotDeviceName(i);
      if (info.deviceName.isEmpty() && juce::isPositiveAndBelow(i, (int) project.deviceSlots.size()))
        info.deviceName = project.deviceSlots[(size_t) i].deviceName;
      // Fallback: nome gravado no routing para este slot (nunca o id interno).
      if (info.deviceName.isEmpty())
      {
        for (const auto& route : project.routing)
        {
          const auto resolved = cuedeck::persistence::migrateEndpointId(route.deviceEndpointId,
                                                                         session.engine().masterSlotIndex());
          if (resolved != info.id)
            continue;
          if (route.deviceLabel.isNotEmpty() && ! route.deviceLabel.startsWith("dev."))
          {
            info.deviceName = route.deviceLabel;
            break;
          }
        }
      }
      info.channelCount = session.engine().getSlotOutputChannelCount(i);
      info.channelNames = session.engine().getSlotOutputChannelNames(i);
      slots.push_back(std::move(info));
    }
    // refresh antes de setSlotHardware para deviceNameFromRouting ter outputRoutes;
    // depois setSlotHardware + refresh para a tabela usar nomes completos.
    routingView.refresh(project.buses, project.routing);
    routingView.setSlotHardware(slots);
  }
  routingView.refresh(project.buses, project.routing);

  // Configurações: updates leves a cada tick; preflight / QR / scan só via refreshSettingsHeavy.
  settingsView.refresh(project.sampleRate, project.bufferSize, outputDevices);
  {
    juce::StringArray slotStatuses;
    for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    {
      auto status = session.engine().slotStatus(i);
      if (status.isEmpty())
        status = cuedeck::u8s(u8"fechado");
      slotStatuses.add(status);
    }
    settingsView.setDeviceSlots(project.deviceSlots, slotStatuses);
  }
  settingsView.setStopAllFadeSec(project.stopAllFadeSec > 0.0 ? project.stopAllFadeSec : 0.1);
  settingsView.setSyncLocked(session.timecode().isLocked());
  settingsView.setPrimaryClockLossPolicy(session.primaryClockLossPolicy());
  settingsView.setPrimaryClockLossStatus(session.primaryClockLossStatus());
  {
    juce::StringArray recent;
    for (const auto& f : session.recentProjects().entries())
      recent.add(f.getFullPathName());
    settingsView.setRecentProjects(recent);
    settingsView.setMediaIngestMode(session.mediaIngestMode());
    settingsView.setAutoSaveState(session.isAutoSaveEnabled(),
                                  session.autoSaveIntervalMinutes());
    {
      const auto& prefs = session.preferences();
      settingsView.setSectionColours(prefs.sectionColourGeral,
                                     prefs.sectionColourAudio,
                                     prefs.sectionColourRemoto,
                                     prefs.sectionColourAtalhos,
                                     prefs.sectionColourMidi,
                                     prefs.sectionColourSync);
      settingsView.setProductionPageMessages(prefs.productionPageMessage,
                                             prefs.productionEndingWarnText);
      settingsView.setCueDefaults(prefs.defaultCueTransition,
                                  prefs.defaultCueFadeInSec,
                                  prefs.defaultCueFadeOutSec,
                                  prefs.defaultCueGainDb,
                                  prefs.defaultCueLoop);
    }
    settingsView.setSnapshotCount((int) project.snapshots.size());
    settingsView.setProjectName(project.name);
    settingsView.setShowLockedHint(session.mode() == cuedeck::app::SessionMode::Espetaculo);
  }
  settingsView.setMidiInputStatus(session.midiInputStatus());
  settingsView.setMidiClockStatus(session.midiClockStatus());
  settingsView.setMidiClockOutEnabled(session.midiClockOut().isEnabled(),
                                      session.midiClockOut().isRunning());
  settingsView.setMtcStatus(session.mtcStatus() + cuedeck::u8s(u8" · ") + session.mscStatus()
                            + cuedeck::u8s(u8" · ") + session.mmcStatus()
                            + cuedeck::u8s(u8" · ") + session.midiOutputFeedbackStatus());
  settingsView.setMasterRecordingStatus(session.masterRecordingStatus(),
                                        session.isMasterRecording());
  {
    const bool allowTone = session.mode() != cuedeck::app::SessionMode::Espetaculo;
    {
      juce::String detail;
      if (testTone.isEnabled())
        detail = testTone.statusLabel();
      settingsView.setTestToneStatus(testTone.isEnabled(), allowTone, detail);
    }
  }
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
  if (auto* rearm = rearmButton(*this))
  {
    const bool panicked = session.engine().isPanicked();
    rearm->setVisible(panicked);
    if (panicked)
      rearm->toFront(false);
  }
  // Não sobrescrever o toast de definições enquanto estiver activo.
  if (savedFlashRemainSec > 0.0)
    return;

  if (session.engine().isPanicked())
    statusBar.setText(cuedeck::u8s(u8"PANIC activo. Prima Rearmar antes do GO."),
                      juce::dontSendNotification);
  else if (session.dispatcher().getLastError().isNotEmpty())
    statusBar.setText(session.dispatcher().getLastError(), juce::dontSendNotification);
  else
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
  // F12 = painel de debug (sempre, mesmo com foco em TextEditor).
  if (key == juce::KeyPress::F12Key
      || keyBindings.resolve(key, cuedeck::control::ActionContext::Global) == "app.debug_trace")
  {
    if (const auto* def = cuedeck::control::ActionCatalog::find("app.debug_trace"))
      if (def->repeat == cuedeck::control::RepeatPolicy::Ignore && key.isCurrentlyDown())
      { /* latch tratado abaixo via dispatch */ }
    onHelpDebugTrace();
    return true;
  }

  // Em campos de texto / captura: só PANIC e debug atravessam (Esc nos diálogos fica local).
  if (textEditorHasKeyboardFocus())
  {
    if (key == juce::KeyPress::escapeKey)
      return false;
    return false;
  }

  if (handleBoundKey(key))
    return true;

  // Atalhos de aplicação ainda fora do catálogo (vistas / exportações).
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
  // Ctrl+1…6: vistas.
  {
    bool switchView = true;
    if (key == juce::KeyPress('1', juce::ModifierKeys::ctrlModifier, 0))
      showView(cuedeck::app::AppView::Cues);
    else if (key == juce::KeyPress('2', juce::ModifierKeys::ctrlModifier, 0))
      showView(cuedeck::app::AppView::Pads);
    else if (key == juce::KeyPress('3', juce::ModifierKeys::ctrlModifier, 0))
      showView(cuedeck::app::AppView::Mixer);
    else if (key == juce::KeyPress('4', juce::ModifierKeys::ctrlModifier, 0))
      showView(cuedeck::app::AppView::Routing);
    else if (key == juce::KeyPress('5', juce::ModifierKeys::ctrlModifier, 0))
      showView(cuedeck::app::AppView::Settings);
    else if (key == juce::KeyPress('6', juce::ModifierKeys::ctrlModifier, 0))
      showView(cuedeck::app::AppView::Biblioteca);
    else
      switchView = false;
    if (switchView)
      return true;
  }
  return false;
}

bool MainComponent::handleBoundKey(const juce::KeyPress& key)
{
  auto ctx = cuedeck::control::ActionContext::Global;
  if (activeCentre == &cuesView)
    ctx = cuedeck::control::ActionContext::CuesList;

  const auto actionId = keyBindings.resolve(key, ctx);
  if (actionId.isEmpty())
    return false;

  const auto* def = cuedeck::control::ActionCatalog::find(actionId);
  if (def != nullptr && def->repeat == cuedeck::control::RepeatPolicy::Ignore)
  {
    if (actionId == "transport.go")
    {
      if (transportKeyLatch.spaceHeld)
        return true;
      transportKeyLatch.spaceHeld = true;
    }
    else if (actionId == "transport.panic")
    {
      if (transportKeyLatch.escapeHeld)
        return true;
      transportKeyLatch.escapeHeld = true;
    }
  }

  return dispatchAction(actionId);
}

bool MainComponent::dispatchAction(const juce::String& actionId)
{
  if (actionId == "transport.go")
  {
    onGo();
    return true;
  }
  if (actionId == "transport.pause_resume")
  {
    onPause();
    return true;
  }
  if (actionId == "transport.stop_all")
  {
    onStop();
    return true;
  }
  if (actionId == "transport.stop_selection")
  {
    onStopSelection();
    return true;
  }
  if (actionId == "transport.panic")
  {
    onPanic();
    return true;
  }
  if (actionId == "transport.rearm")
  {
    if (! session.engine().isPanicked())
      return true;
    session.engine().clearPanic();
    generalPauseActive = false;
    generalPauseCueIds.clear();
    statusBar.setText(cuedeck::u8s(u8"Motor rearmado."), juce::dontSendNotification);
    refreshAll();
    return true;
  }
  if (actionId == "transport.play")
  {
    onPlayActiveCue();
    return true;
  }
  if (actionId == "transport.next_standby")
  {
    session.cues().nudgeStandby(1);
    refreshAll();
    return true;
  }
  if (actionId == "transport.prev_standby")
  {
    session.cues().nudgeStandby(-1);
    refreshAll();
    return true;
  }
  if (actionId == "app.save")
  {
    onSave();
    return true;
  }
  if (actionId == "app.open")
  {
    onLoad();
    return true;
  }
  if (actionId == "app.preflight")
  {
    showView(cuedeck::app::AppView::Settings);
    settingsView.openPreflightPanel();
    return true;
  }
  if (actionId == "app.debug_trace")
  {
    onHelpDebugTrace();
    return true;
  }
  if (actionId == "edit.open_audio")
  {
    openAudioEditorForSelection();
    return true;
  }
  if (actionId == "transport.correct_last_go")
  {
    onCorrectLastGo();
    return true;
  }
  if (actionId == "edit.undo")
  {
    performUndo();
    return true;
  }
  if (actionId == "edit.redo")
  {
    performRedo();
    return true;
  }
  return false;
}

void MainComponent::pushProjectUndo()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    return;
  projectUndo.pushBeforeChange(session.store().getProject().cues);
}

void MainComponent::performUndo()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Desfazer bloqueado em Espetáculo."), juce::dontSendNotification);
    return;
  }
  if (textEditorHasKeyboardFocus())
    return;
  auto cues = session.store().getProject().cues;
  if (! projectUndo.undo(cues))
  {
    statusBar.setText(cuedeck::u8s(u8"Nada a desfazer."), juce::dontSendNotification);
    return;
  }
  session.store().getProjectMutable().cues = std::move(cues);
  session.store().markDirty();
  session.cues().setCues(session.store().getProject().cues);
  statusBar.setText(cuedeck::u8s(u8"Desfeito."), juce::dontSendNotification);
  refreshAll();
}

void MainComponent::performRedo()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Refazer bloqueado em Espetáculo."), juce::dontSendNotification);
    return;
  }
  if (textEditorHasKeyboardFocus())
    return;
  auto cues = session.store().getProject().cues;
  if (! projectUndo.redo(cues))
  {
    statusBar.setText(cuedeck::u8s(u8"Nada a refazer."), juce::dontSendNotification);
    return;
  }
  session.store().getProjectMutable().cues = std::move(cues);
  session.store().markDirty();
  session.cues().setCues(session.store().getProject().cues);
  statusBar.setText(cuedeck::u8s(u8"Refeito."), juce::dontSendNotification);
  refreshAll();
}

void MainComponent::onPlayActiveCue()
{
  const int index = session.cues().selectedIndex();
  const auto& cues = session.store().getProject().cues;
  if (! juce::isPositiveAndBelow(index, (int) cues.size()))
  {
    statusBar.setText(cuedeck::u8s(u8"Sem selecção para Play."), juce::dontSendNotification);
    return;
  }
  juce::String error;
  if (! session.dispatcher().playCueIndependent(cues[(size_t) index].id, error) && error.isNotEmpty())
    statusBar.setText(error, juce::dontSendNotification);
  refreshAll();
}

void MainComponent::onStopSelection()
{
  const int index = session.cues().selectedIndex();
  const auto& cues = session.store().getProject().cues;
  if (! juce::isPositiveAndBelow(index, (int) cues.size()))
    return;
  session.dispatcher().stopCue(cues[(size_t) index].id);
  refreshAll();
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
  // Arranque do cronómetro: syncShowStopwatch() em refreshAll (qualquer via de GO).
  refreshAll();
  if (err.isNotEmpty())
    statusBar.setText(err, juce::dontSendNotification);
}

void MainComponent::onCorrectLastGo()
{
  juce::String error;
  if (! session.dispatcher().correctLastGo(error))
  {
    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    return;
  }
  statusBar.setText(cuedeck::u8s(u8"Último GO corrigido — standby rearmada."),
                    juce::dontSendNotification);
  refreshAll();
}

void MainComponent::openAudioEditorForSelection()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Editor de áudio bloqueado em Espetáculo."),
                      juce::dontSendNotification);
    return;
  }
  const int index = session.cues().selectedIndex();
  const auto& cues = session.store().getProject().cues;
  if (! juce::isPositiveAndBelow(index, (int) cues.size()))
  {
    statusBar.setText(cuedeck::u8s(u8"Seleccione uma cue de áudio."), juce::dontSendNotification);
    return;
  }
  const auto& cue = cues[(size_t) index];
  if (! cue.type.equalsIgnoreCase("Audio") && cue.type.isNotEmpty())
  {
    statusBar.setText(cuedeck::u8s(u8"Editor apenas para cues de áudio."), juce::dontSendNotification);
    return;
  }
  const auto media = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
  if (audioEditWindow == nullptr)
    audioEditWindow = std::make_unique<AudioEditWindow>();
  audioEditWindow->onApply = [this](const juce::String& cueId,
                                    const cuedeck::audio::AudioEditDocument& doc)
  {
    pushProjectUndo();
    session.store().updateCueAudioEdit(cueId, doc);
    refreshAll();
  };
  const auto previewFile = media.existsAsFile() ? media : juce::File();
  audioEditWindow->openForCue(cue, previewFile);
}

void MainComponent::analyseSelectedCueLoudness()
{
  if (analyseBusy)
    return;
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    cueInspector.setAnalyseStatus(cuedeck::u8s(u8"Bloqueado em Espetáculo"), false);
    statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se altera o ganho das cues."),
                      juce::dontSendNotification);
    return;
  }
  const int index = session.cues().selectedIndex();
  const auto& cues = session.store().getProject().cues;
  if (! juce::isPositiveAndBelow(index, (int) cues.size()))
    return;
  const auto cue = cues[(size_t) index];
  const auto file = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
  if (! file.existsAsFile())
  {
    cueInspector.setAnalyseStatus(cuedeck::u8s(u8"Sem ficheiro de áudio"), false);
    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
                                           cuedeck::u8s(u8"Analisar áudio"),
                                           cuedeck::u8s(u8"A cue não tem ficheiro de áudio."));
    return;
  }

  analyseBusy = true;
  cueInspector.setAnalyseStatus(cuedeck::u8s(u8"A analisar…"), true);
  statusBar.setText(cuedeck::u8s(u8"A analisar áudio…"), juce::dontSendNotification);

  juce::Component::SafePointer<MainComponent> safe(this);
  const auto cueId = cue.id;
  const auto fadeSec = cue.fadeSec;
  const auto currentGain = cue.gainDb;
  const auto startSec = cue.startSec;
  const auto endSec = cue.endSec;
  const auto fileCopy = file;

  juce::Thread::launch([safe, fileCopy, cueId, fadeSec, currentGain, startSec, endSec]
  {
    cuedeck::audio::LoudnessEstimateResult estimate;
    juce::String error;
    const bool ok = cuedeck::audio::estimateLoudnessOffline(
      fileCopy, estimate, error, startSec, endSec);

    juce::MessageManager::callAsync([safe, ok, estimate, error, cueId, fadeSec, currentGain]
    {
      if (safe == nullptr)
        return;
      safe->analyseBusy = false;
      if (! ok)
      {
        safe->cueInspector.setAnalyseStatus(cuedeck::u8s(u8"Falha na análise"), false);
        safe->statusBar.setText(error, juce::dontSendNotification);
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
                                               cuedeck::u8s(u8"Analisar áudio"),
                                               error);
        return;
      }

      // Estimativa é do ficheiro (sem ganho). O offset absoluto para −23 LUFS
      // torna-se normalizeOffsetDb; o slider de ganho fica a 0.
      const double absoluteOffset = juce::jlimit(
        -48.0, 24.0,
        cuedeck::audio::gainDbToReachTargetLufs(estimate.integratedLufsApprox, -23.0));
      double existingOffset = 0.0;
      for (const auto& c : safe->session.store().getProject().cues)
        if (c.id == cueId) { existingOffset = c.normalizeOffsetDb; break; }
      const double proposedGain = absoluteOffset; // nome histórico = offset a gravar
      const bool noChange = std::abs(proposedGain - (currentGain + existingOffset)) < 0.05;

      if (noChange)
      {
        safe->cueInspector.setAnalyseStatus(cuedeck::u8s(u8"Sem alterações — já ≈ −23 LUFS"), false);
        safe->statusBar.setText(cuedeck::u8s(u8"Análise: sem alterações de ganho."),
                                juce::dontSendNotification);
      }
      else
      {
        safe->cueInspector.setAnalyseStatus(
          cuedeck::u8s(u8"Análise pronta — aguarda normalizar"), false);
      }

      const auto msg = cuedeck::u8s(u8"Análise EBU R128 (libebur128):\n")
                       + cuedeck::u8s(u8"LUFS integrado: ") + juce::String(estimate.integratedLufsApprox, 1)
                       + "\n"
                       + cuedeck::u8s(u8"Short-term: ") + juce::String(estimate.shortTermLufsApprox, 1)
                       + " LUFS\n"
                       + cuedeck::u8s(u8"True peak: ") + juce::String(estimate.truePeakDbApprox, 1)
                       + " dBTP\n\n"
                       + cuedeck::u8s(u8"Após normalizar (−23 LUFS):\n")
                       + cuedeck::u8s(u8"• Trim implícito: ") + juce::String(proposedGain, 1) + " dB\n"
                       + cuedeck::u8s(u8"• Slider de ganho: 0 dB (continua livre)\n")
                       + cuedeck::u8s(u8"• Saídas: sem alteração\n\n")
                       + cuedeck::u8s(u8"O ficheiro WAV/MP3 original não é reescrito.\n")
                       + cuedeck::u8s(u8"O efeito aplica-se na reprodução (GO).");

      auto options = juce::MessageBoxOptions()
                       .withIconType(juce::MessageBoxIconType::InfoIcon)
                       .withTitle(cuedeck::u8s(u8"Analisar áudio"))
                       .withMessage(msg)
                       .withButton(noChange
                                     ? cuedeck::u8s(u8"OK")
                                     : cuedeck::u8s(u8"Normalizar ganho"), 1)
                       .withButton(juce::MessageBoxButtonOptions {
                                     cuedeck::u8s(u8"Fechar"), 0 }
                                     .withRole(juce::MessageBoxButtonRole::cancel));

      juce::AlertWindow::showAsync(options, [safe, cueId, proposedGain, fadeSec, noChange, currentGain](int r)
      {
        if (safe == nullptr)
          return;
        if (r != 1 || noChange)
        {
          if (r == 0)
            safe->cueInspector.setAnalyseStatus(
              noChange ? cuedeck::u8s(u8"Sem alterações")
                       : cuedeck::u8s(u8"Normalização cancelada"),
              false);
          return;
        }

        safe->cueInspector.setAnalyseStatus(cuedeck::u8s(u8"A normalizar…"), true);
        safe->statusBar.setText(cuedeck::u8s(u8"A aplicar trim de normalização…"),
                                juce::dontSendNotification);
        safe->pushProjectUndo();
        // Offset LUFS + ganho do utilizador a 0 (trim livre no slider).
        if (! safe->session.store().applyCueNormalizeOffset(cueId, proposedGain))
        {
          safe->cueInspector.setAnalyseStatus(cuedeck::u8s(u8"Falha ao normalizar"), false);
          safe->statusBar.setText(cuedeck::u8s(u8"Não foi possível aplicar a normalização."),
                                  juce::dontSendNotification);
          return;
        }
        juce::ignoreUnused(fadeSec);
        safe->session.engine().setLiveCueGainDb(cueId, proposedGain);
        safe->session.cues().setCues(safe->session.store().getProject().cues);
        safe->session.cues().selectById(cueId);
        safe->refreshAll();
        // Garantir badge + ganho 0 mesmo se o refresh anterior foi curto-circuitado.
        if (const auto* sel = safe->session.cues().selectedCue())
          safe->cueInspector.setCue(sel);
        safe->cueInspector.updateNormalizeTrimLabel();
        const auto done = cuedeck::u8s(u8"Concluído — Normalizado (trim ")
                          + juce::String(proposedGain, 1)
                          + cuedeck::u8s(u8" dB; ganho 0; ficheiro intacto)");
        safe->cueInspector.setAnalyseStatus(done, false);
        safe->cueInspector.resized();
        safe->statusBar.setText(
          cuedeck::u8s(u8"Normalização: offset ") + juce::String(proposedGain, 1)
            + cuedeck::u8s(u8" dB; slider de ganho a 0 dB"),
          juce::dontSendNotification);
      });
    });
  });
}

void MainComponent::onPause()
{
  if (generalPauseActive)
  {
    session.engine().resumeCueIds(generalPauseCueIds);
    generalPauseCueIds.clear();
    generalPauseActive = false;
  }
  else
  {
    generalPauseCueIds = session.engine().pauseAllCapturingIds();
    generalPauseActive = ! generalPauseCueIds.empty();
    if (! generalPauseActive)
    {
      // Nada a tocar: manter comportamento antigo de retomar pausas manuais.
      session.engine().resumeAll();
    }
  }
  refreshAll();
}

void MainComponent::onStop()
{
  generalPauseActive = false;
  generalPauseCueIds.clear();
  session.dispatcher().dispatch(cuedeck::control::Command::StopAll);
  refreshAll();
}

bool MainComponent::requestQuit(std::function<void()> onConfirmed)
{
  {
    auto& eng = session.engine();
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "requestQuit.begin",
        "dirty=" + juce::String(session.store().isDirty() ? "yes" : "no")
            + " updateBusy=" + juce::String(updateService.isBusy() ? "yes" : "no")
            + " voices=" + juce::String(eng.activeVoiceCount())
            + " audioOpen=" + juce::String(eng.isPrimaryDeviceOpen() ? "yes" : "no")
            + " device=\"" + eng.getPrimaryDeviceName() + "\"",
        true);
  }

  if (quitDialogOpen)
  {
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "requestQuit.blocked", cuedeck::u8s(u8"diálogo de saída já aberto"));
    return false;
  }

  if (updateService.isBusy() || updateUiBlocking || updateProgressDialog != nullptr)
  {
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "requestQuit.blocked", cuedeck::u8s(u8"atualização em curso"));
    juce::AlertWindow::showMessageBoxAsync(
      juce::AlertWindow::WarningIcon,
      cuedeck::u8s(u8"Atualização em curso"),
      cuedeck::u8s(u8"Não é possível fechar o CueDeck enquanto a atualização "
                   u8"está a descarregar ou a preparar-se.\n\n"
                   u8"Aguarde a conclusão ou cancele a descarga no diálogo."));
    statusBar.setText(cuedeck::u8s(u8"Fecho adiado: atualização em curso."),
                      juce::dontSendNotification);
    return false;
  }

  quitDialogOpen = true;
  const bool dirty = session.store().isDirty();
  const auto message = dirty
    ? cuedeck::u8s(u8"Há alterações por guardar no projecto actual.\n\n")
        + cuedeck::u8s(u8"• Guardar — grava e fecha\n")
        + cuedeck::u8s(u8"• Não guardar — fecha sem gravar\n")
        + cuedeck::u8s(u8"• Fechar mesmo — fecha sem gravar\n")
        + cuedeck::u8s(u8"• Cancelar — continua no CueDeck")
    : cuedeck::u8s(u8"Quer fechar o CueDeck?\n\n")
        + cuedeck::u8s(u8"Não há alterações por guardar. Pode Guardar na mesma, ")
        + cuedeck::u8s(u8"fechar, ou cancelar.");

  auto options = juce::MessageBoxOptions()
                   .withIconType(juce::MessageBoxIconType::QuestionIcon)
                   .withTitle(cuedeck::u8s(u8"Sair do CueDeck"))
                   .withMessage(message)
                   .withButton(cuedeck::u8s(u8"Guardar"), 1)
                   .withButton(cuedeck::u8s(u8"Não guardar"), 2)
                   .withButton(cuedeck::u8s(u8"Fechar mesmo"), 3)
                   .withButton(juce::MessageBoxButtonOptions {
                                 cuedeck::u8s(u8"Cancelar"), 0 }
                                 .withRole(juce::MessageBoxButtonRole::cancel));

  juce::Component::SafePointer<MainComponent> safe(this);
  juce::AlertWindow::showAsync(options, [safe, onConfirmed](int result)
  {
    if (safe == nullptr)
      return;
    safe->quitDialogOpen = false;
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "requestQuit.dialogResult",
        "result=" + juce::String(result)
            + cuedeck::u8s(u8" (0=cancelar 1=guardar 2=não guardar 3=fechar mesmo)"));
    if (result == 0 || onConfirmed == nullptr)
      return;
    if (result == 1)
      safe->completeQuitAfterSaveChoice(std::move(onConfirmed), true);
    else if (result == 2 || result == 3)
      safe->completeQuitAfterSaveChoice(std::move(onConfirmed), false);
  });
  return false;
}

void MainComponent::completeQuitAfterSaveChoice(std::function<void()> onConfirmed, bool shouldSave)
{
  cuedeck::diagnostics::DebugTrace::logLifecycle(
      "requestQuit.completeChoice",
      juce::String("shouldSave=") + (shouldSave ? "true" : "false"));
  if (shouldSave)
  {
    juce::String error;
    if (! session.saveProject(error))
    {
      cuedeck::diagnostics::DebugTrace::logLifecycle(
          "requestQuit.saveFailed", error);
      statusBar.setText(error.isNotEmpty()
                          ? error
                          : cuedeck::u8s(u8"Não foi possível guardar. O CueDeck não foi fechado."),
                        juce::dontSendNotification);
      refreshAll();
      return;
    }
  }
  if (onConfirmed)
    onConfirmed();
}

void MainComponent::showStartupWelcome()
{
  juce::StringArray recent;
  for (const auto& f : session.recentProjects().entries())
    recent.add(f.getFullPathName());
  startupWelcome.setRecentProjects(recent);

  startupWelcome.onOpenOtherProject = [this]
  {
    onLoad();
    // onLoad é assíncrono; o painel fecha-se quando o ficheiro carregar com sucesso.
  };
  startupWelcome.onOpenRecent = [this](const juce::File& file)
  {
    juce::String error;
    if (! session.loadProjectFromFile(file, error))
    {
      const auto msg = error.isNotEmpty() ? error : cuedeck::u8s(u8"Não foi possível abrir o recente.");
      statusBar.setText(msg, juce::dontSendNotification);
      juce::AlertWindow::showMessageBoxAsync(
        juce::AlertWindow::WarningIcon,
        cuedeck::u8s(u8"Não foi possível abrir o projecto"),
        msg);
      return;
    }
    dismissStartupWelcome();
    applyWindowState(cuedeck::persistence::UiWindowStateStore::resolveForOpen(
      session.store().getProject().windowState));
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
    promptResolveMissingMedia();
  };
  startupWelcome.onNewBlankProject = [this]
  {
    juce::String error;
    if (! session.resetToBlankProject(error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    dismissStartupWelcome();
    statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  };
  startupWelcome.onOpenTemplate = [this]
  {
    juce::String error;
    if (! session.resetToDemoProject(error))
    {
      if (error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      return;
    }
    dismissStartupWelcome();
    statusBar.setText(cuedeck::u8s(u8"Modelo demo carregado (sem autoplay)."),
                      juce::dontSendNotification);
    refreshAll();
  };

  startupWelcomeVisible = true;
  addAndMakeVisible(startupWelcome);
  startupWelcome.setBounds(getLocalBounds());
  startupWelcome.toFront(true);
}

void MainComponent::dismissStartupWelcome()
{
  startupWelcomeVisible = false;
  startupWelcome.setVisible(false);
  removeChildComponent(&startupWelcome);
}

void MainComponent::onPanic()
{
  generalPauseActive = false;
  generalPauseCueIds.clear();
  session.dispatcher().dispatch(cuedeck::control::Command::Panic);
  session.timecode().clearLock();
  refreshAll();
}

cuedeck::persistence::UiWindowState MainComponent::captureWindowState() const
{
  cuedeck::persistence::UiWindowState s;
  s.present = true;
  s.layoutVersion = 2;
  s.playbackOpen = playbackOpen;
  s.libraryOpen = libraryOpen;
  s.inspectorOpen = inspectorOpen;
  s.mixerOpen = cuesMixerOpen;
  s.libraryWidth = libraryWidth;
  s.libraryHeight = libraryHeight;
  s.inspectorWidth = inspectorWidth;
  s.mixerHeight = mixerHeight;
  if (auto* top = getTopLevelComponent())
  {
    const auto b = top->getBounds();
    s.windowX = b.getX();
    s.windowY = b.getY();
    s.windowW = b.getWidth();
    s.windowH = b.getHeight();
    if (auto* dw = dynamic_cast<juce::DocumentWindow*>(top))
      s.windowMaximised = dw->isFullScreen() || (dw->getPeer() != nullptr && false);
  }
  return s;
}

void MainComponent::applyWindowState(const cuedeck::persistence::UiWindowState& state)
{
  if (! state.present)
    return;

  playbackOpen = state.playbackOpen;
  libraryOpen = state.libraryOpen;
  inspectorOpen = state.inspectorOpen;
  cuesMixerOpen = state.mixerOpen;
  libraryWidth = juce::jlimit(160, 640, state.libraryWidth);
  libraryHeight = juce::jlimit(120, 480, state.libraryHeight > 0 ? state.libraryHeight : 200);
  inspectorWidth = juce::jlimit(200, 600, state.inspectorWidth);
  mixerHeight = juce::jlimit(150, 500, state.mixerHeight);
  playbackToggle.setToggleState(playbackOpen, juce::dontSendNotification);
  libraryToggle.setToggleState(libraryOpen, juce::dontSendNotification);
  inspectorToggle.setToggleState(inspectorOpen, juce::dontSendNotification);
  styleMixerToggle();

  if (auto* top = getTopLevelComponent())
  {
    if (state.windowW > 0 && state.windowH > 0
        && state.windowX >= 0 && state.windowY >= 0)
    {
      top->setBounds(state.windowX, state.windowY, state.windowW, state.windowH);
    }
    else if (state.windowW > 0 && state.windowH > 0)
    {
      top->centreWithSize(state.windowW, state.windowH);
    }
  }
  resized();
}

void MainComponent::persistWindowStateEverywhere()
{
  const auto state = captureWindowState();
  session.store().getProjectMutable().windowState = state;
  cuedeck::persistence::UiWindowStateStore::saveMachine(state);
}

bool MainComponent::openProjectFromPath(const juce::File& file, juce::String& error)
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    error = cuedeck::u8s(u8"Em Espetáculo não se reabre projecto.");
    statusBar.setText(error, juce::dontSendNotification);
    return false;
  }
  if (! cuedeck::app::ProjectFileTypes::isProjectFile(file) || ! file.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro de projecto inválido.");
    statusBar.setText(error, juce::dontSendNotification);
    return false;
  }
  skippedMissingCueIds.clear();
  if (! session.loadProjectFromFile(file, error))
  {
    const auto msg = error.isNotEmpty() ? error : cuedeck::u8s(u8"Não foi possível abrir o projecto.");
    statusBar.setText(msg, juce::dontSendNotification);
    juce::AlertWindow::showMessageBoxAsync(
      juce::AlertWindow::WarningIcon,
      cuedeck::u8s(u8"Não foi possível abrir o projecto"),
      msg);
    return false;
  }
  projectUndo.clear();
  dismissStartupWelcome();
  applyWindowState(cuedeck::persistence::UiWindowStateStore::resolveForOpen(
    session.store().getProject().windowState));
  statusBar.setText(session.lastStatus(), juce::dontSendNotification);
  refreshAll();
  promptResolveMissingMedia();
  return true;
}

void MainComponent::onSave()
{
  persistWindowStateEverywhere();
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
                          : cuedeck::app::AppPaths::documentsRoot();
  auto suggested = session.demoProjectPath().getFileName();
  if (suggested.isEmpty() || suggested.endsWithIgnoreCase(".json"))
    suggested = juce::File(suggested).getFileNameWithoutExtension() + ".cuedeck";
  if (! suggested.containsChar('.'))
    suggested << ".cuedeck";

  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Guardar projecto (só ficheiro, sem copiar media)…"),
    startDir.getChildFile(suggested),
    cuedeck::app::ProjectFileTypes::saveWildcard);
  constexpr auto browserFlags = juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting;
  chooser->launchAsync(browserFlags, [this, chooser](const juce::FileChooser& fc)
  {
    auto file = fc.getResult();
    if (file == juce::File())
      return;
    file = cuedeck::app::ProjectFileTypes::withDefaultExtension(file);
    persistWindowStateEverywhere();
    juce::String error;
    if (! session.saveProjectToFile(file, error) && error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    else
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
    refreshAll();
  });
}

void MainComponent::onSaveWithLibrary()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se guarda pacote com biblioteca."),
                      juce::dontSendNotification);
    return;
  }

  // Por defeito: pasta. ZIP é alternativa opcional no diálogo.
  auto* ask = new juce::AlertWindow(
    cuedeck::u8s(u8"Guardar projecto com biblioteca"),
    cuedeck::u8s(u8"Cria uma pasta com o .cuedeck e uma subpasta media/ "
                 u8"(nome fixo) com cópias dos áudios referenciados.\n\n"
                 u8"Por defeito fica só a pasta. O ZIP é opcional para transporte."),
    juce::AlertWindow::QuestionIcon);
  ask->addButton(cuedeck::u8s(u8"Pasta (predefinido)"), 1,
                 juce::KeyPress(juce::KeyPress::returnKey));
  ask->addButton(cuedeck::u8s(u8"Pasta + ZIP"), 2);
  ask->addButton(cuedeck::u8s(u8"Cancelar"), 0,
                 juce::KeyPress(juce::KeyPress::escapeKey));
  ask->enterModalState(true, juce::ModalCallbackFunction::create(
    [this](int result)
    {
      if (result != 1 && result != 2)
        return;
      const bool asZip = (result == 2);

      const auto startDir = session.demoProjectPath().getParentDirectory().exists()
                              ? session.demoProjectPath().getParentDirectory()
                              : cuedeck::app::AppPaths::documentsRoot();
      auto suggested = session.demoProjectPath().getFileNameWithoutExtension();
      if (suggested.isEmpty())
        suggested = "CueDeckProject";

      auto chooser = std::make_shared<juce::FileChooser>(
        cuedeck::u8s(u8"Escolher nome da pasta do pacote…"),
        startDir.getChildFile(suggested + ".cuedeck"),
        "*.cuedeck");
      constexpr auto browserFlags = juce::FileBrowserComponent::saveMode
                                  | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting;
      chooser->launchAsync(browserFlags, [this, chooser, asZip](const juce::FileChooser& fc)
      {
        auto file = fc.getResult();
        if (file == juce::File())
          return;
        if (! file.hasFileExtension(".cuedeck"))
          file = file.withFileExtension(".cuedeck");
        persistWindowStateEverywhere();
        juce::String error;
        if (! session.saveProjectWithLibrary(file, asZip, error) && error.isNotEmpty())
          statusBar.setText(error, juce::dontSendNotification);
        else
          statusBar.setText(session.lastStatus(), juce::dontSendNotification);
        refreshAll();
      });
    }), true);
}

void MainComponent::promptResolveMissingMedia()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
    return;

  auto missing = session.missingAudioMedia();
  cuedeck::persistence::MissingMediaEntry first;
  bool found = false;
  for (const auto& m : missing)
  {
    if (skippedMissingCueIds.contains(m.ownerId))
      continue;
    first = m;
    found = true;
    break;
  }
  if (! found)
    return;

  const int remaining = (int) missing.size();
  auto* ask = new juce::AlertWindow(
    cuedeck::u8s(u8"Media em falta"),
    cuedeck::u8s(u8"Há ") + juce::String(remaining)
      + cuedeck::u8s(u8" ficheiro(s) de áudio em falta.\n\nEste:\n")
      + first.label + "\n" + first.storedPath
      + cuedeck::u8s(u8"\n\nLocalizar e gravar o novo caminho no projecto?"),
    juce::AlertWindow::WarningIcon);
  ask->addButton(cuedeck::u8s(u8"Localizar…"), 1,
                 juce::KeyPress(juce::KeyPress::returnKey));
  ask->addButton(cuedeck::u8s(u8"Saltar este"), 2);
  ask->addButton(cuedeck::u8s(u8"Parar"), 0,
                 juce::KeyPress(juce::KeyPress::escapeKey));
  ask->enterModalState(true, juce::ModalCallbackFunction::create(
    [this, first](int result)
    {
      if (result == 2)
      {
        skippedMissingCueIds.addIfNotAlreadyThere(first.ownerId);
        juce::MessageManager::callAsync([this] { promptResolveMissingMedia(); });
        return;
      }
      if (result != 1)
        return;

      auto chooser = std::make_shared<juce::FileChooser>(
        cuedeck::u8s(u8"Localizar ficheiro em falta…"),
        juce::File(first.storedPath).getParentDirectory(),
        "*.wav;*.aiff;*.aif;*.flac;*.mp3;*.ogg");
      constexpr auto flags = juce::FileBrowserComponent::openMode
                           | juce::FileBrowserComponent::canSelectFiles;
      chooser->launchAsync(flags, [this, chooser, cueId = first.ownerId](const juce::FileChooser& fc)
      {
        const auto file = fc.getResult();
        if (file == juce::File())
          return;
        juce::String error;
        if (! session.resolveMissingCueMedia(cueId, file, error) && error.isNotEmpty())
          statusBar.setText(error, juce::dontSendNotification);
        else
          statusBar.setText(session.lastStatus(), juce::dontSendNotification);
        refreshAll();
        // Continuar com os restantes, se houver.
        promptResolveMissingMedia();
      });
    }), true);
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
                          : cuedeck::app::AppPaths::documentsRoot();
  auto chooser = std::make_shared<juce::FileChooser>(
    cuedeck::u8s(u8"Reabrir projecto CueDeck"),
    startDir,
    cuedeck::app::ProjectFileTypes::openWildcard);
  constexpr auto browserFlags = juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles;
  chooser->launchAsync(browserFlags, [this, chooser](const juce::FileChooser& fc)
  {
    const auto file = fc.getResult();
    if (file == juce::File())
      return;

    juce::String error;
    if (openProjectFromPath(file, error))
      return;

    juce::String backupError;
    if (session.restoreProjectFromBackup(backupError))
    {
      dismissStartupWelcome();
      statusBar.setText(session.lastStatus(), juce::dontSendNotification);
      refreshAll();
      return;
    }

    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    refreshAll();
  });
}

void MainComponent::importLibraryFiles(const juce::StringArray& files)
{
  juce::String error;
  session.importLibraryFiles(files, error);
  refreshAll();
  statusBar.setText(error.isNotEmpty() ? error : session.lastStatus(), juce::dontSendNotification);
}

void MainComponent::importLibrary()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo) return;
  libraryChooser = std::make_unique<juce::FileChooser>(cuedeck::u8s(u8"Importar áudio para a biblioteca"), juce::File(), "*.wav;*.aiff;*.aif;*.flac;*.mp3;*.ogg");
  libraryChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
    [safe = juce::Component::SafePointer<MainComponent>(this)](const juce::FileChooser& chooser)
    {
      if (safe == nullptr) return;
      juce::StringArray files;
      for (const auto& file : chooser.getResults()) files.add(file.getFullPathName());
      if (! files.isEmpty()) safe->importLibraryFiles(files);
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

juce::String MainComponent::effectChainStatus(const juce::String& busId)
{
  size_t count = 0;
  for (const auto& bus : session.store().getProject().buses)
    if (bus.id == busId) count = bus.pluginChain.plugins.size();
  if (count == 0)
    return cuedeck::u8s(u8"A saída não tem efeitos.");
  const auto error = session.engine().getBusPluginChainError(busId);
  if (error.isNotEmpty())
    return cuedeck::u8s(u8"Efeitos guardados, mas a saída está sem processamento: ") + error;
  if (session.engine().isBusPluginChainActive(busId))
    return cuedeck::u8s(u8"Efeitos ativos na saída: ") + juce::String((int) count) + ".";
  return cuedeck::u8s(u8"Efeitos guardados; serão carregados quando o dispositivo de áudio iniciar.");
}

void MainComponent::onOpenPlugin()
{
  showView(cuedeck::app::AppView::Mixer);
  statusBar.setText(cuedeck::u8s(u8"Configuração VST3 (Mixer): seleccione um master, adicione um módulo e abra o edit controller."),
                    juce::dontSendNotification);
}

void MainComponent::applyLibraryMediaPath(const juce::String& path)
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se atribui ficheiro a cues."),
                      juce::dontSendNotification);
    return;
  }

  juce::String error;
  if (session.cues().selectedCue() == nullptr)
  {
    // Sem cue activa: criar Áudio e atribuir (mesmo fluxo que «Nova cue Áudio»).
    const auto id = session.insertBlankAudioCue(error);
    if (id.isEmpty())
    {
      refreshAll();
      statusBar.setText(error.isNotEmpty() ? error
                                           : cuedeck::u8s(u8"Não foi possível criar uma cue Áudio."),
                        juce::dontSendNotification);
      return;
    }
  }

  const juce::File file = juce::File::isAbsolutePath(path)
                            ? juce::File(path)
                            : cuedeck::media::MediaLibrary::resolvePath(path);
  if (! session.assignFileToSelectedCue(file, error))
  {
    refreshAll();
    statusBar.setText(error.isNotEmpty() ? error
                                         : cuedeck::u8s(u8"Não foi possível atribuir o ficheiro."),
                      juce::dontSendNotification);
    return;
  }

  if (const auto* cue = session.cues().selectedCue())
  {
    if (cue->name.trim().isEmpty()
        || cue->name.equalsIgnoreCase("Audio")
        || cue->name.equalsIgnoreCase(cuedeck::u8s(u8"Áudio")))
    {
      session.store().renameCue(cue->id, file.getFileNameWithoutExtension());
      session.cues().setCues(session.store().getProject().cues);
      session.cues().selectById(cue->id);
    }
  }

  refreshAll();
  statusBar.setText(session.lastStatus(), juce::dontSendNotification);
}

void MainComponent::openLibraryAndAssignMedia()
{
  if (session.mode() == cuedeck::app::SessionMode::Espetaculo)
  {
    statusBar.setText(cuedeck::u8s(u8"Em Espetáculo não se atribui ficheiro a cues."),
                      juce::dontSendNotification);
    return;
  }
  showView(cuedeck::app::AppView::Cues);
  libraryOpen = true;
  inspectorOpen = true;
  resized();
  menuItemsChanged();
  statusBar.setText(cuedeck::u8s(u8"Biblioteca aberta — escolha um ficheiro ou arraste-o para o inspetor."),
                    juce::dontSendNotification);
  onImportCueMedia();
}

void MainComponent::onNewProject()
{
  juce::String error;
  if (! session.resetToBlankProject(error))
  {
    if (error.isNotEmpty())
      statusBar.setText(error, juce::dontSendNotification);
    return;
  }
  projectUndo.clear();
  statusBar.setText(session.lastStatus(), juce::dontSendNotification);
  refreshAll();
}

juce::StringArray MainComponent::getMenuBarNames()
{
  return { cuedeck::tr("menu.file"), cuedeck::tr("menu.view"),
           cuedeck::tr("menu.panels"), cuedeck::tr("menu.help") };
}

void MainComponent::applyUiLanguage()
{
  sideNav.retranslate();
  settingsView.retranslate();
  settingsView.setUiLanguage(cuedeck::app::Localization::instance().getLanguage());
  cueLibrary.retranslate();
  libraryView.panel.retranslate();
  startupWelcome.retranslate();
  playbackToggle.setButtonText(cuedeck::tr("playback.panel"));
  menuItemsChanged();
  repaint();
}

juce::File MainComponent::resolveManualIndex() const
{
  const auto lang = cuedeck::app::Localization::instance().getLanguage();
  const auto tryPath = [&](const juce::File& root) -> juce::File
  {
    const auto localized = root.getChildFile(lang).getChildFile("index.html");
    if (localized.existsAsFile())
      return localized;
    const auto pt = root.getChildFile("pt-PT").getChildFile("index.html");
    if (pt.existsAsFile())
      return pt;
    const auto legacy = root.getChildFile("index.html");
    if (legacy.existsAsFile())
      return legacy;
    return {};
  };

  const auto besideExe = tryPath(juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                     .getSiblingFile("manual"));
  if (besideExe.existsAsFile())
    return besideExe;
  return tryPath(juce::File(CUEDECK_SOURCE_DIR).getChildFile("docs").getChildFile("manual"));
}

juce::File MainComponent::resolveAboutPage() const
{
  const auto lang = cuedeck::app::Localization::instance().getLanguage();
  const auto tryPath = [&](const juce::File& root) -> juce::File
  {
    const auto localized = root.getChildFile(lang).getChildFile("sobre.html");
    if (localized.existsAsFile())
      return localized;
    const auto pt = root.getChildFile("pt-PT").getChildFile("sobre.html");
    if (pt.existsAsFile())
      return pt;
    const auto legacy = root.getChildFile("sobre.html");
    if (legacy.existsAsFile())
      return legacy;
    return {};
  };

  const auto besideExe = tryPath(juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                                     .getSiblingFile("manual"));
  if (besideExe.existsAsFile())
    return besideExe;
  return tryPath(juce::File(CUEDECK_SOURCE_DIR).getChildFile("docs").getChildFile("manual"));
}

juce::PopupMenu MainComponent::getMenuForIndex(int topLevelIndex, const juce::String&)
{
  juce::PopupMenu menu;
  const bool live = session.mode() == cuedeck::app::SessionMode::Espetaculo;
  const auto currentView = session.currentView();
  const bool onCuesView = currentView == cuedeck::app::AppView::Cues;
  const bool onPadsView = currentView == cuedeck::app::AppView::Pads;
  const bool onLibraryView = currentView == cuedeck::app::AppView::Biblioteca;

  if (topLevelIndex == 0)
  {
    menu.addItem(cmdFileNew, cuedeck::u8s(u8"Novo projecto"), ! live);
    menu.addItem(cmdFileOpen, cuedeck::u8s(u8"Abrir…"), ! live);
    menu.addSeparator();
    menu.addItem(cmdFileSave, cuedeck::u8s(u8"Guardar"), true);
    menu.addItem(cmdFileSaveAs, cuedeck::u8s(u8"Guardar projecto…"), ! live);
    menu.addItem(cmdFileSaveWithLibrary,
                 cuedeck::u8s(u8"Guardar projecto com biblioteca…"), ! live);
    {
      juce::PopupMenu historyMenu;
      const auto versions = session.projectVersionHistory();
      if (versions.empty())
      {
        historyMenu.addItem(1, cuedeck::u8s(u8"(sem versões)"), false);
      }
      else
      {
        int i = 0;
        for (const auto& v : versions)
        {
          if (i >= 10)
            break;
          historyMenu.addItem(cmdFileHistoryBase + i,
                              cuedeck::u8s(u8"Restaurar ") + v.label,
                              ! live);
          ++i;
        }
      }
      menu.addSubMenu(cuedeck::u8s(u8"Histórico de versões"), historyMenu, ! live);
    }
    menu.addSeparator();
    menu.addItem(cmdFileImport,
                 (onCuesView || onLibraryView)
                   ? cuedeck::u8s(u8"Importar áudio para a biblioteca…")
                   : cuedeck::u8s(u8"Importar áudio…"),
                 ! live);
    menu.addSeparator();
    menu.addItem(cmdFileQuit, "Sair");
  }
  else if (topLevelIndex == 1)
  {
    using cuedeck::app::AppView;
    const auto current = session.currentView();
    menu.addItem(cmdViewCues, "Cues", true, current == AppView::Cues);
    menu.addItem(cmdViewPads, "Pads", true, current == AppView::Pads);
    menu.addItem(cmdViewMixer, "Mixer", true, current == AppView::Mixer);
    menu.addItem(cmdViewRouting,
                 cuedeck::u8s(u8"Saídas (Configurações → Áudio)"),
                 true,
                 current == AppView::Settings && settingsView.isAudioSectionActive());
    menu.addItem(cmdViewBiblioteca, "Biblioteca", true, current == AppView::Biblioteca);
    menu.addItem(cmdViewSettings, cuedeck::u8s(u8"Configurações"), true, current == AppView::Settings);
  }
  else if (topLevelIndex == 2)
  {
    menu.addItem(cmdPanelLibrary, "Biblioteca", onCuesView || onPadsView, libraryOpen);
    menu.addItem(cmdPanelInspector, "Detalhes", onCuesView, inspectorOpen);
    menu.addItem(cmdPanelMixer, cuedeck::u8s(u8"Mixer (área de cues)"), onCuesView, cuesMixerOpen);
    menu.addItem(cmdPanelPlayback, cuedeck::u8s(u8"Em reprodução"), onCuesView, playbackOpen);
    menu.addSeparator();
    menu.addItem(cmdPanelReset, "Repor layout", onCuesView || onPadsView);
  }
  else if (topLevelIndex == 3)
  {
    menu.addItem(cmdHelpManual, "Manual do operador");
    menu.addItem(cmdHelpCheckUpdates, cuedeck::u8s(u8"Verificar atualizações…"));
    menu.addSeparator();
    menu.addItem(cmdHelpDebugTrace, cuedeck::u8s(u8"Debug…"), true, false);
    menu.addSeparator();
    menu.addItem(cmdHelpAbout, "Sobre o CueDeck");
  }
  return menu;
}

void MainComponent::menuItemSelected(int menuItemID, int)
{
  if (menuItemID >= cmdFileHistoryBase && menuItemID < cmdFileHistoryBase + 10)
  {
    const auto versions = session.projectVersionHistory();
    const int index = menuItemID - cmdFileHistoryBase;
    if (index >= 0 && index < (int) versions.size())
    {
      juce::String error;
      if (! session.restoreProjectVersion(versions[(size_t) index].file, error) && error.isNotEmpty())
        statusBar.setText(error, juce::dontSendNotification);
      else
      {
        applyWindowState(cuedeck::persistence::UiWindowStateStore::resolveForOpen(
          session.store().getProject().windowState));
        statusBar.setText(session.lastStatus(), juce::dontSendNotification);
      }
      refreshAll();
      promptResolveMissingMedia();
    }
    return;
  }

  switch (menuItemID)
  {
    case cmdFileNew: onNewProject(); break;
    case cmdFileOpen: onLoad(); break;
    case cmdFileSave: onSave(); break;
    case cmdFileSaveAs: onSaveAs(); break;
    case cmdFileSaveWithLibrary: onSaveWithLibrary(); break;
    case cmdFileImport:
      if (session.currentView() == cuedeck::app::AppView::Pads)
        onImportCueMedia();
      else
        importLibrary();
      break;
    case cmdFileQuit:
      cuedeck::diagnostics::DebugTrace::logLifecycle(
          "menu.File.Quit", "comando Sair do menu Ficheiro", true);
      if (auto* app = juce::JUCEApplication::getInstance())
        app->systemRequestedQuit();
      break;
    case cmdViewCues: showView(cuedeck::app::AppView::Cues); break;
    case cmdViewPads: showView(cuedeck::app::AppView::Pads); break;
    case cmdViewMixer: showView(cuedeck::app::AppView::Mixer); break;
    case cmdViewRouting: showView(cuedeck::app::AppView::Routing); break;
    case cmdViewBiblioteca: showView(cuedeck::app::AppView::Biblioteca); break;
    case cmdViewSettings: showView(cuedeck::app::AppView::Settings); break;
    case cmdPanelLibrary:
      libraryOpen = ! libraryOpen;
      resized();
      break;
    case cmdPanelInspector:
      inspectorOpen = ! inspectorOpen;
      resized();
      break;
    case cmdPanelMixer:
      cuesMixerOpen = ! cuesMixerOpen;
      styleMixerToggle();
      resized();
      break;
    case cmdPanelPlayback:
      playbackOpen = ! playbackOpen;
      resized();
      break;
    case cmdPanelReset:
      // Em Pads manter a biblioteca aberta (é o caminho principal de atribuição).
      libraryOpen = session.currentView() == cuedeck::app::AppView::Pads;
      cuesMixerOpen = playbackOpen = false;
      inspectorOpen = true;
      libraryWidth = 240;
      libraryHeight = 200;
      inspectorWidth = 360;
      mixerHeight = 236;
      mixerView.restoreFxPanelLayout();
      resized();
      break;
    case cmdHelpManual: onHelpManual(); break;
    case cmdHelpCheckUpdates: onHelpCheckUpdates(); break;
    case cmdHelpDebugTrace: onHelpDebugTrace(); break;
    case cmdHelpAbout: onHelpAbout(); break;
    default: break;
  }
  menuItemsChanged();
}

void MainComponent::onHelpManual()
{
  const auto file = resolveManualIndex();
  if (file.existsAsFile())
  {
    file.startAsProcess();
    statusBar.setText(cuedeck::u8s(u8"Manual do utilizador aberto."), juce::dontSendNotification);
    return;
  }
  juce::URL("https://github.com/andremonteiro1291-dotcom/CueDeck/blob/main/docs/manual/index.html")
      .launchInDefaultBrowser();
  statusBar.setText(cuedeck::u8s(u8"Manual online aberto no browser."), juce::dontSendNotification);
}

void MainComponent::onHelpDebugTrace()
{
  if (debugTraceWindow == nullptr)
    debugTraceWindow = std::make_unique<DebugTraceWindow>();
  debugTraceWindow->setVisible(true);
  debugTraceWindow->toFront(true);
  statusBar.setText(cuedeck::u8s(u8"Painel de debug aberto (F12)."), juce::dontSendNotification);
}

void MainComponent::onHelpAbout()
{
  const auto file = resolveAboutPage();
  if (file.existsAsFile())
  {
    file.startAsProcess();
    statusBar.setText(cuedeck::u8s(u8"Sobre o CueDeck aberto."), juce::dontSendNotification);
    return;
  }

  // Fallback sem HTML: diálogo simples com a mesma mensagem de produto.
  const auto version = cuedeck::app::UpdateService::currentVersion();
  juce::AlertWindow::showMessageBoxAsync(
      juce::AlertWindow::InfoIcon,
      cuedeck::u8s(u8"Sobre o CueDeck"),
      "CueDeck " + version + "\n\n"
          + cuedeck::u8s(u8"Operação de áudio para teatro, eventos e música ao vivo.\n")
          + cuedeck::u8s(u8"Licença AGPLv3. Sem certificação de hardware neste marco.\n\n")
          + "https://github.com/andremonteiro1291-dotcom/CueDeck");
}

void MainComponent::onHelpCheckUpdates()
{
  statusBar.setText(cuedeck::u8s(u8"A verificar atualizações no GitHub…"),
                    juce::dontSendNotification);

  updateService.checkForUpdates([this](bool ok, cuedeck::app::UpdateService::ReleaseInfo info, juce::String error)
  {
    if (! ok)
    {
      statusBar.setText(error.isNotEmpty() ? error
                                           : cuedeck::u8s(u8"Não foi possível verificar atualizações."),
                        juce::dontSendNotification);
      const auto releasesUrl = info.htmlUrl.isNotEmpty()
                                 ? info.htmlUrl
                                 : juce::String("https://github.com/andremonteiro1291-dotcom/CueDeck/releases");
      auto* ask = new juce::AlertWindow(
          cuedeck::u8s(u8"Atualizações"),
          error.isNotEmpty() ? error : cuedeck::u8s(u8"Falha na verificação."),
          juce::AlertWindow::WarningIcon);
      ask->addButton(cuedeck::u8s(u8"Abrir no GitHub"), 1, juce::KeyPress(juce::KeyPress::returnKey));
      ask->addButton(cuedeck::u8s(u8"Fechar"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
      ask->enterModalState(true, juce::ModalCallbackFunction::create(
          [releasesUrl](int result)
          {
            if (result == 1)
              juce::URL(releasesUrl).launchInDefaultBrowser();
          }),
          true);
      return;
    }

    if (! info.newerThanCurrent)
    {
      statusBar.setText(cuedeck::u8s(u8"Versão atualizada (")
                            + cuedeck::app::UpdateService::currentVersion() + ").",
                        juce::dontSendNotification);
      juce::AlertWindow::showMessageBoxAsync(
          juce::AlertWindow::InfoIcon,
          cuedeck::u8s(u8"Atualizações"),
          cuedeck::u8s(u8"A versão está atualizada.\n\nVersão instalada: ")
              + cuedeck::app::UpdateService::currentVersion()
              + cuedeck::u8s(u8"\nÚltima release no GitHub: ")
              + (info.tagName.isNotEmpty() ? info.tagName : cuedeck::u8s(u8"(desconhecida)")));
      return;
    }

    const bool canInstall = info.assetDownloadUrl.isNotEmpty();
    auto* ask = new juce::AlertWindow(
        cuedeck::u8s(u8"Atualização disponível"),
        cuedeck::u8s(u8"Há uma versão mais recente no GitHub.\n\n")
            + cuedeck::u8s(u8"Instalada: ") + cuedeck::app::UpdateService::currentVersion() + "\n"
            + cuedeck::u8s(u8"Disponível: ") + info.tagName + "\n"
            + (canInstall
                 ? (cuedeck::u8s(u8"Pacote: ") + info.assetName + "\n\n"
                    + cuedeck::u8s(u8"Descarregar e preparar a atualização agora?"))
                 : cuedeck::u8s(
                       u8"\nEsta release não tem pacote anexado.\n"
                       u8"Pode abrir a página no GitHub para descarregar manualmente.")),
        juce::AlertWindow::QuestionIcon);
    if (canInstall)
      ask->addButton(cuedeck::u8s(u8"Descarregar"), 1, juce::KeyPress(juce::KeyPress::returnKey));
    ask->addButton(cuedeck::u8s(u8"Abrir no GitHub"), 2);
    ask->addButton(cuedeck::u8s(u8"Fechar"), 0, juce::KeyPress(juce::KeyPress::escapeKey));
    ask->enterModalState(true, juce::ModalCallbackFunction::create(
        [this, info](int result)
        {
          if (result == 2)
          {
            if (info.htmlUrl.isNotEmpty())
              juce::URL(info.htmlUrl).launchInDefaultBrowser();
            return;
          }
          if (result != 1)
            return;

          updateDownloadProgress = 0.0;
          updateUiBlocking = true;
          const auto targetVer = info.tagName.isNotEmpty() ? info.tagName : info.version;
          updateProgressDialog = std::make_unique<UpdateProgressDialog>(
              updateDownloadProgress,
              targetVer,
              info.body,
              [this]
              {
                updateService.cancel();
              });
          updateProgressDialog->showModal();

          statusBar.setText(cuedeck::u8s(u8"A descarregar atualização…"), juce::dontSendNotification);
          updateService.downloadAndPrepare(
              info,
              [this](double progress)
              {
                updateDownloadProgress = progress;
                const int pct = (int) std::round(progress * 100.0);
                if (updateProgressDialog != nullptr)
                {
                  updateProgressDialog->setStatusText(
                      cuedeck::u8s(u8"A descarregar… ") + juce::String(pct) + "%");
                  updateProgressDialog->toFront(true);
                }
                statusBar.setText(cuedeck::u8s(u8"A descarregar atualização… ")
                                      + juce::String(pct) + "%",
                                  juce::dontSendNotification);
              },
              [this](bool preparedOk, cuedeck::app::UpdateService::PreparedUpdate prepared,
                     juce::String prepareError)
              {
                if (updateProgressDialog != nullptr)
                {
                  if (updateProgressDialog->isCurrentlyModal())
                    updateProgressDialog->exitModalState(1);
                  updateProgressDialog.reset();
                }
                updateUiBlocking = false;

                if (! preparedOk)
                {
                  statusBar.setText(prepareError, juce::dontSendNotification);
                  auto* err = new juce::AlertWindow(
                      cuedeck::u8s(u8"Atualização"),
                      prepareError.isNotEmpty() ? prepareError
                                                : cuedeck::u8s(u8"Falha na descarga ou preparação."),
                      juce::AlertWindow::WarningIcon);
                  err->addButton(cuedeck::u8s(u8"Fechar"), 0,
                                 juce::KeyPress(juce::KeyPress::escapeKey));
                  err->setAlwaysOnTop(true);
                  err->enterModalState(true, nullptr, true);
                  return;
                }

                statusBar.setText(cuedeck::u8s(u8"MSI pronto a instalar."),
                                  juce::dontSendNotification);

                struct RestartToggle final : juce::Component
                {
                  juce::ToggleButton button { cuedeck::u8s(u8"Reiniciar a app após instalar") };
                  RestartToggle()
                  {
                    button.setToggleState(true, juce::dontSendNotification);
                    addAndMakeVisible(button);
                    setSize(360, 28);
                  }
                  void resized() override { button.setBounds(getLocalBounds()); }
                };

                auto* finish = new juce::AlertWindow(
                    cuedeck::u8s(u8"Instalador MSI pronto"),
                    cuedeck::u8s(u8"O instalador MSI foi descarregado.\n")
                        + cuedeck::u8s(u8"Versão: ")
                        + (prepared.version.isNotEmpty() ? prepared.version
                                                         : cuedeck::u8s(u8"(desconhecida)"))
                        + cuedeck::u8s(u8"\n\n"
                                       u8"Ao instalar, o CueDeck fecha e o Windows pede permissão "
                                       u8"de administrador (UAC) para o MSI.\n"
                                       u8"A instalação continua mesmo depois do fecho.\n"
                                       u8"Se a opção estiver marcada, a app reabre sozinha."),
                    juce::AlertWindow::QuestionIcon);
                auto* restartToggle = new RestartToggle();
                finish->addCustomComponent(restartToggle);
                finish->addButton(cuedeck::u8s(u8"Instalar MSI e fechar"), 1,
                                  juce::KeyPress(juce::KeyPress::returnKey));
                finish->addButton(cuedeck::u8s(u8"Mais tarde"), 0,
                                  juce::KeyPress(juce::KeyPress::escapeKey));
                finish->setAlwaysOnTop(true);

                const auto helper = prepared.helperScript;
                finish->enterModalState(true, juce::ModalCallbackFunction::create(
                    [this, helper, restartToggle](int result)
                    {
                      const bool restart = restartToggle != nullptr
                                             && restartToggle->button.getToggleState();
                      delete restartToggle;

                      if (result != 1)
                      {
                        statusBar.setText(
                            cuedeck::u8s(u8"MSI descarregado. Pode instalar mais tarde."),
                            juce::dontSendNotification);
                        return;
                      }

                      if (! helper.existsAsFile())
                      {
                        statusBar.setText(
                            cuedeck::u8s(u8"Script de instalação MSI em falta."),
                            juce::dontSendNotification);
                        return;
                      }

                      juce::String launchError;
                      if (! cuedeck::app::UpdateService::launchPreparedHelper(
                              helper, restart, launchError))
                      {
                        statusBar.setText(launchError, juce::dontSendNotification);
                        auto* fail = new juce::AlertWindow(
                            cuedeck::u8s(u8"Atualização"),
                            launchError,
                            juce::AlertWindow::WarningIcon);
                        fail->addButton(cuedeck::u8s(u8"Fechar"), 0);
                        fail->setAlwaysOnTop(true);
                        fail->enterModalState(true, nullptr, true);
                        return;
                      }

                      statusBar.setText(
                          restart ? cuedeck::u8s(u8"A fechar para instalar MSI e reiniciar…")
                                  : cuedeck::u8s(u8"A fechar para instalar MSI (sem reinício)…"),
                          juce::dontSendNotification);

                      // Fecho directo (sem diálogo de sair): o MSI destacado completa a instalação.
                      updateUiBlocking = false;
                      if (auto* app = juce::JUCEApplication::getInstance())
                        app->quit();
                    }),
                    true);
              });
        }),
        true);
  });
}
}


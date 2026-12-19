#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

#include "app/AppSession.h"
#include "app/UpdateService.h"
#include "control/KeyBindingStore.h"
#include "persistence/ProjectUndoStack.h"
#include "persistence/UiWindowStateStore.h"
#include "ui/SideNav.h"
#include "ui/LookAndFeelTokens.h"
#include "ui/TopBar.h"
#include "ui/TransportBar.h"
#include "ui/views/CueInspector.h"
#include "ui/views/CueLibraryPanel.h"
#include "ui/views/CuesView.h"
#include "ui/views/MixerView.h"
#include "ui/views/PadsView.h"
#include "ui/views/LibraryView.h"
#include "ui/views/RoutingView.h"
#include "ui/views/SettingsView.h"
#include "ui/views/StartupWelcomePanel.h"
#include "ui/views/AudioEditWindow.h"
#include "ui/DebugTraceWindow.h"
#include "ui/UpdateProgressDialog.h"
#include "audio/AudioPrefetchService.h"
#include "audio/TestToneGenerator.h"
#include "remote/RemoteFailoverTransport.h"

namespace cuedeck::ui
{
class MainComponent final : public juce::Component,
                            public juce::MenuBarModel,
                            public juce::DragAndDropContainer,
                            private juce::Timer
{
public:
  MainComponent();
  ~MainComponent() override;

  void paint(juce::Graphics& g) override;
  void resized() override;
  bool keyPressed(const juce::KeyPress& key) override;

  /** true = pode sair já; false = diálogo assíncrono em curso (callback chama quit). */
  bool requestQuit(std::function<void()> onConfirmed);

  /** Abre .cuedeck / .json (duplo-clique / CLI). Devolve false se falhar. */
  bool openProjectFromPath(const juce::File& file, juce::String& error);

  juce::StringArray getMenuBarNames() override;
  juce::PopupMenu getMenuForIndex(int topLevelIndex, const juce::String& menuName) override;
  void menuItemSelected(int menuItemID, int topLevelIndex) override;

private:
  class WorkspaceDivider final : public juce::Component
  {
  public:
    bool vertical = true;
    std::function<void(int)> onMove;
    void paint(juce::Graphics& g) override
    {
      g.fillAll(juce::Colour(0xff1a222f));
      g.setColour(juce::Colour(0xff52e2d2).withAlpha(0.45f));
      const auto r = getLocalBounds().toFloat();
      if (vertical)
        g.fillRoundedRectangle(r.getCentreX() - 1.0f, r.getY() + 10.0f, 2.0f, r.getHeight() - 20.0f, 1.0f);
      else
        g.fillRoundedRectangle(r.getX() + 10.0f, r.getCentreY() - 1.0f, r.getWidth() - 20.0f, 2.0f, 1.0f);
    }
    void mouseDown(const juce::MouseEvent&) override { lastDistance = 0; }
    void mouseDrag(const juce::MouseEvent& event) override
    {
      const int distance = vertical ? event.getDistanceFromDragStartX() : event.getDistanceFromDragStartY();
      const int delta = distance - lastDistance;
      lastDistance = distance;
      if (onMove) onMove(delta);
    }
  private:
    int lastDistance = 0;
  };
  void importLibrary();
  void importLibraryFiles(const juce::StringArray& files);
  void timerCallback() override;
  void refreshAll();
  /** Dados pesados das Configurações (dispositivos / preflight / QR) por separador. */
  void refreshSettingsHeavy(const juce::String& sectionId);
  void showView(cuedeck::app::AppView view);
  void wireCallbacks();
  void wireLibraryPanel(CueLibraryPanel& panel);
  void layoutCuesWorkspace(juce::Rectangle<int> area);
  /** Pads + painel Biblioteca à esquerda (drag para atribuir media). */
  void layoutPadsWorkspace(juce::Rectangle<int> area);
  void styleMixerToggle();
  void applyLibraryMediaPath(const juce::String& path);
  void openLibraryAndAssignMedia();
  void onNewProject();

  void onGo();
  void onPause();
  void onStop();
  void onPanic();
  void onPlayActiveCue();
  void onStopSelection();
  bool dispatchAction(const juce::String& actionId);
  bool handleBoundKey(const juce::KeyPress& key);
  /** Snapshot antes de mutação estrutural (não transporte). */
  void pushProjectUndo();
  void performUndo();
  void performRedo();
  void onSave();
  void onSaveAs();
  /** Guarda projecto + pasta media/ (ZIP opcional no diálogo). */
  void onSaveWithLibrary();
  void onLoad();
  /** Após abrir: pedir substituição e gravar o projecto se o utilizador localizar ficheiros. */
  void promptResolveMissingMedia();
  cuedeck::persistence::UiWindowState captureWindowState() const;
  void applyWindowState(const cuedeck::persistence::UiWindowState& state);
  void persistWindowStateEverywhere();
  void onOpenPlugin();
  juce::String effectChainStatus(const juce::String& busId);
  void onImportCueMedia();
  void onHelpManual();
  void onHelpAbout();
  void onHelpCheckUpdates();
  void onHelpDebugTrace();
  void showStartupWelcome();
  void dismissStartupWelcome();
  void applyUiLanguage();
  juce::File resolveManualIndex() const;
  juce::File resolveAboutPage() const;
  void completeQuitAfterSaveChoice(std::function<void()> onConfirmed, bool shouldSave);
  /** Agenda apply+save das Configurações (debounce). */
  void scheduleSettingsCommit();
  void commitSettingsNow();
  /** Grava o projecto se dirty e mostra «Guardado com sucesso». */
  void persistAndFlashSaved();
  void flashSavedStatus();
  void scheduleProjectPersist();

  enum MenuCommand : int
  {
    cmdFileNew = 1,
    cmdFileOpen,
    cmdFileSave,
    cmdFileSaveAs,
    cmdFileSaveWithLibrary,
    cmdFileHistoryBase = 900, // 900…909 = até 10 versões
    cmdFileImport,
    cmdFileQuit,
    cmdViewCues,
    cmdViewPads,
    cmdViewMixer,
    cmdViewRouting,
    cmdViewBiblioteca,
    cmdViewSettings,
    cmdPanelLibrary,
    cmdPanelInspector,
    cmdPanelMixer,
    cmdPanelPlayback,
    cmdPanelReset,
    cmdHelpManual,
    cmdHelpCheckUpdates,
    cmdHelpAbout,
    cmdHelpDebugTrace
  };

  tokens::LookAndFeel lookAndFeel;
  cuedeck::app::AppSession session;
  cuedeck::app::UpdateService updateService;

  TopBar topBar;
  juce::MenuBarComponent menuBar { this };
  SideNav sideNav;
  TransportBar transportBar;

  CuesView cuesView;
  CueInspector cueInspector;
  CueLibraryPanel cueLibrary;
  juce::Viewport cueInspectorViewport;
  juce::TextButton mixerToggle { "Mixer" };
  juce::TextButton libraryToggle { "Biblioteca" }, inspectorToggle { "Detalhes" };
  juce::TextButton playbackToggle;
  juce::Label playbackTitle;
  PadsView::NowPlayingPanel playbackPanel;
  juce::Viewport playbackViewport;
  bool playbackOpen = false;
  WorkspaceDivider libraryDivider, inspectorDivider, mixerDivider;
  bool libraryOpen = false, inspectorOpen = true;
  int libraryWidth = 240, inspectorWidth = 360, mixerHeight = 236;
  /** Altura da biblioteca quando o layout empilha (ecrã estreito). */
  int libraryHeight = 200;
  std::unique_ptr<juce::FileChooser> libraryChooser;
  bool cuesMixerOpen = false;

  PadsView padsView;
  MixerView mixerView;
  LibraryView libraryView;
  RoutingView routingView;
  SettingsView settingsView;
  StartupWelcomePanel startupWelcome;
  bool startupWelcomeVisible { true };

  juce::Label statusBar;
  /** Toast flutuante de confirmação (definições guardadas) — acima do conteúdo. */
  juce::Label savedToast;
  juce::Label masterLabel;
  juce::Slider masterSlider;
  /** nullptr = Desktop: cobre menus popup noutra HWND (senão tooltips do «Nova cue» falham). */
  juce::TooltipWindow tooltipWindow { nullptr, 400 };
  std::unique_ptr<DebugTraceWindow> debugTraceWindow;

  /** Diálogo modal de progresso da atualização (barra + estado). */
  std::unique_ptr<UpdateProgressDialog> updateProgressDialog;
  double updateDownloadProgress { 0.0 };
  /** true enquanto o fluxo de atualização exige bloquear o fecho. */
  bool updateUiBlocking { false };

  juce::String groupCandidateId;
  juce::Component* activeCentre { nullptr };
  double autosaveAccumSec { 0.0 };
  /** Debounce apply+save das Configurações (segundos restantes). */
  double settingsCommitRemainSec { 0.0 };
  bool settingsCommitPending { false };
  /** Toast «Guardado com sucesso» (segundos restantes). */
  double savedFlashRemainSec { 0.0 };
  int lastHighlightedPad { -1 };
  bool quitDialogOpen { false };
  /** Cue ids saltados no resolvedor de media nesta sessão. */
  juce::StringArray skippedMissingCueIds;
  cuedeck::control::KeyBindingStore keyBindings;
  cuedeck::persistence::ProjectUndoStack projectUndo;
  /** Instâncias pausadas pelo comando geral (retoma selectiva). */
  std::vector<juce::String> generalPauseCueIds;
  bool generalPauseActive { false };

  std::unique_ptr<AudioEditWindow> audioEditWindow;
  cuedeck::audio::AudioPrefetchService prefetchService;
  cuedeck::audio::TestToneGenerator testTone;
  cuedeck::remote::RemoteFailoverTransport failoverTransport;

  void openAudioEditorForSelection();
  void onCorrectLastGo();
  void analyseSelectedCueLoudness();

  bool analyseBusy = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};
}

#include <juce_gui_basics/juce_gui_basics.h>

#include "BrandData.h"
#include "app/CrashDump.h"
#include "app/Localization.h"
#include "app/UpdateService.h"
#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"
#include "ui/MainComponent.h"
#include "ui/LookAndFeelTokens.h"

class CueDeckApplication final : public juce::JUCEApplication
{
public:
  const juce::String getApplicationName() override { return "CueDeck"; }
  const juce::String getApplicationVersion() override
  {
    return cuedeck::app::UpdateService::currentVersion();
  }
  bool moreThanOneInstanceAllowed() override { return false; }

  void initialise(const juce::String& commandLine) override
  {
    cuedeck::app::installCrashDumpHandler();

    if (commandLine.containsWholeWordIgnoreCase("--smoke"))
    {
      // Arranque mínimo sem bloquear CI/CTest numa janela interactiva.
      smokeOk = true;
      quit();
      return;
    }

    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "startup.begin",
        "version=" + getApplicationVersion()
            + " cmdline=\"" + commandLine + "\""
            + " os=" + juce::SystemStats::getOperatingSystemName());

    // Carregar catálogos i18n antes de qualquer componente UI.
    cuedeck::app::Localization::instance().initialise("pt-PT");

    mainWindow = std::make_unique<MainWindow>(getApplicationName());

    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "startup.ready",
        cuedeck::u8s(u8"mainWindow criada; UI visível"));

    openProjectFromCommandLine(commandLine);
  }

  void anotherInstanceStarted(const juce::String& commandLine) override
  {
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "anotherInstanceStarted", commandLine);
    openProjectFromCommandLine(commandLine);
    if (mainWindow != nullptr)
      mainWindow->toFront(true);
  }

  void shutdown() override
  {
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "shutdown.begin",
        "a libertar MainWindow",
        true);
    mainWindow = nullptr;
    cuedeck::diagnostics::DebugTrace::logLifecycle("shutdown.done");
  }

  void systemRequestedQuit() override
  {
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "systemRequestedQuit",
        juce::String("forceQuit=") + (forceQuit ? "true" : "false")
            + " reason=" + lastQuitReason,
        true);

    if (forceQuit)
    {
      cuedeck::diagnostics::DebugTrace::logLifecycle(
          "quit.forced", "a chamar JUCEApplication::quit()");
      quit();
      return;
    }

    if (mainWindow != nullptr)
    {
      if (auto* main = dynamic_cast<cuedeck::ui::MainComponent*>(mainWindow->getContentComponent()))
      {
        if (! main->requestQuit([this]
            {
              cuedeck::diagnostics::DebugTrace::logLifecycle(
                  "quit.confirmed",
                  cuedeck::u8s(u8"utilizador confirmou no diálogo; forceQuit=true"));
              forceQuit = true;
              systemRequestedQuit();
            }))
        {
          cuedeck::diagnostics::DebugTrace::logLifecycle(
              "quit.deferred",
              cuedeck::u8s(u8"diálogo assíncrono / actualização a bloquear — ainda não sai"));
          return;
        }
      }
    }

    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "quit.immediate", cuedeck::u8s(u8"sem diálogo — a chamar quit()"));
    quit();
  }

  void suspended() override
  {
    cuedeck::diagnostics::DebugTrace::logLifecycle(
        "app.suspended",
        "sistema suspendeu a app (sleep / session lock)",
        true);
    juce::JUCEApplication::suspended();
  }

  void resumed() override
  {
    cuedeck::diagnostics::DebugTrace::logLifecycle("app.resumed");
    juce::JUCEApplication::resumed();
  }

  int getAppReturnCode()
  {
    return smokeOk ? 0 : (mainWindow != nullptr ? 0 : 0);
  }

  class MainWindow final : public juce::DocumentWindow
  {
  public:
    explicit MainWindow(const juce::String& name)
      : DocumentWindow(name,
                       cuedeck::ui::tokens::background,
                       DocumentWindow::allButtons)
    {
      setUsingNativeTitleBar(true);
      const auto icon = juce::ImageFileFormat::loadFrom(
        cuedeck_brand::CueDeck_Simbolo_256_png,
        cuedeck_brand::CueDeck_Simbolo_256_pngSize);
      if (icon.isValid())
        setIcon(icon);
      setContentOwned(new cuedeck::ui::MainComponent(), true);
      setResizable(true, true);
      centreWithSize(1440, 900);
      setVisible(true);
    }

    void closeButtonPressed() override
    {
      if (auto* app = dynamic_cast<CueDeckApplication*>(juce::JUCEApplication::getInstance()))
        app->lastQuitReason = "window_close";
      cuedeck::diagnostics::DebugTrace::logLifecycle(
          "window.closeButtonPressed",
          cuedeck::u8s(u8"botão fechar da janela principal"),
          true);
      juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

  private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
  };

private:
  void openProjectFromCommandLine(const juce::String& commandLine)
  {
    if (mainWindow == nullptr)
      return;
    auto* main = dynamic_cast<cuedeck::ui::MainComponent*>(mainWindow->getContentComponent());
    if (main == nullptr)
      return;

    juce::StringArray tokens;
    tokens.addTokens(commandLine.trim(), true);
    for (const auto& token : tokens)
    {
      auto path = token.unquoted().trim();
      if (path.isEmpty() || path.startsWithChar('-'))
        continue;
      const juce::File file(path);
      if (! file.existsAsFile())
        continue;
      if (! (file.hasFileExtension(".cuedeck") || file.hasFileExtension(".json")))
        continue;
      juce::String error;
      main->openProjectFromPath(file, error);
      break;
    }
  }

  std::unique_ptr<MainWindow> mainWindow;
  bool smokeOk = false;
  bool forceQuit = false;
  juce::String lastQuitReason { "app_cmd" };
};

START_JUCE_APPLICATION(CueDeckApplication)

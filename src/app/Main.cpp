#include <juce_gui_basics/juce_gui_basics.h>

#include "BrandData.h"
#include "app/CrashDump.h"
#include "app/Localization.h"
#include "app/UpdateService.h"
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

    // Carregar catálogos i18n antes de qualquer componente UI.
    cuedeck::app::Localization::instance().initialise("pt-PT");

    mainWindow = std::make_unique<MainWindow>(getApplicationName());
    openProjectFromCommandLine(commandLine);
  }

  void anotherInstanceStarted(const juce::String& commandLine) override
  {
    openProjectFromCommandLine(commandLine);
    if (mainWindow != nullptr)
      mainWindow->toFront(true);
  }

  void shutdown() override
  {
    mainWindow = nullptr;
  }

  void systemRequestedQuit() override
  {
    if (forceQuit)
    {
      quit();
      return;
    }

    if (mainWindow != nullptr)
    {
      if (auto* main = dynamic_cast<cuedeck::ui::MainComponent*>(mainWindow->getContentComponent()))
      {
        if (! main->requestQuit([this]
            {
              forceQuit = true;
              systemRequestedQuit();
            }))
          return;
      }
    }

    quit();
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
};

START_JUCE_APPLICATION(CueDeckApplication)

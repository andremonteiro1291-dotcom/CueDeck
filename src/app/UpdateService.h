#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>

namespace cuedeck::app
{
/**
 * Verifica e aplica atualizações a partir das GitHub Releases do CueDeck.
 * Formato suportado pela atualização in-app: **MSI** (WiX).
 */
class UpdateService final
{
public:
  static constexpr const char* kOwner = "andremonteiro1291-dotcom";
  static constexpr const char* kRepo = "CueDeck";

  struct ReleaseInfo
  {
    juce::String tagName;
    juce::String version;
    juce::String name;
    juce::String body;
    juce::String htmlUrl;
    juce::String assetName;
    juce::String assetDownloadUrl;
    juce::int64 assetSize = 0;
    bool newerThanCurrent = false;
  };

  /** Resultado da descarga + preparação (antes da instalação confirmada). */
  struct PreparedUpdate
  {
    juce::File downloadedFile;   // .msi descarregado
    juce::File helperScript;     // .cmd que corre msiexec (UAC) + reinício opcional
    bool alreadyLaunched = false;
    juce::String version;
  };

  static juce::String currentVersion();
  static int compareVersions(const juce::String& a, const juce::String& b);

  void checkForUpdates(std::function<void(bool ok, ReleaseInfo info, juce::String error)> onFinished);

  /**
   * Descarrega o MSI para pasta temporária e prepara o script de instalação elevada.
   * Não corre o MSI até launchPreparedHelper. onProgress 0..1; onFinished na message thread.
   */
  void downloadAndPrepare(const ReleaseInfo& info,
                          std::function<void(double progress)> onProgress,
                          std::function<void(bool ok, PreparedUpdate prepared, juce::String error)> onFinished);

  /**
   * Lança o script de instalação MSI em processo destacado (UAC / msiexec).
   * @param restartAfter se true, o script inicia CueDeck.exe após o MSI terminar.
   */
  static bool launchPreparedHelper(const juce::File& helperScript, bool restartAfter, juce::String& error);

  void cancel();
  bool isBusy() const noexcept { return busy.load(); }

private:
  std::atomic<bool> cancelFlag { false };
  std::atomic<bool> busy { false };
  juce::ThreadPool pool { 1 };

  static juce::String stripVersionPrefix(juce::String v);
  static bool pickMsiAsset(const juce::var& assets, ReleaseInfo& info, juce::String& error);
  static bool prepareMsiPackage(const juce::File& downloaded, const ReleaseInfo& info,
                                PreparedUpdate& out, juce::String& error);
  static void logStep(const juce::String& message);
};
}

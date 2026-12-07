#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>

namespace cuedeck::app
{
/** Verifica e aplica atualizações a partir das GitHub Releases do CueDeck. */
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

  /** Versão embutida (PROJECT_VERSION / JUCE_APPLICATION_VERSION_STRING). */
  static juce::String currentVersion();

  /** Compara versões semânticas simples (maior = mais recente). Ignora prefixo 'v'. */
  static int compareVersions(const juce::String& a, const juce::String& b);

  /**
   * Consulta /repos/{owner}/{repo}/releases/latest na thread de fundo.
   * onFinished corre na message thread.
   */
  void checkForUpdates(std::function<void(bool ok, ReleaseInfo info, juce::String error)> onFinished);

  /**
   * Descarrega o asset para um ficheiro temporário e prepara a instalação
   * (MSI → msiexec; ZIP/EXE portátil → script de substituição + relaunch).
   * onProgress 0..1; onFinished na message thread.
   */
  void downloadAndInstall(const ReleaseInfo& info,
                          std::function<void(double progress)> onProgress,
                          std::function<void(bool ok, juce::String error)> onFinished);

  void cancel();

private:
  std::atomic<bool> cancelFlag { false };
  juce::ThreadPool pool { 1 };

  static juce::String stripVersionPrefix(juce::String v);
  static bool pickAsset(const juce::var& assets, ReleaseInfo& info, juce::String& error);
  static bool launchInstaller(const juce::File& downloaded, const ReleaseInfo& info, juce::String& error);
};
}

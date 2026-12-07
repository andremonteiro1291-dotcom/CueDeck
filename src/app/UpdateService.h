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

  /** Resultado da descarga + preparação (antes do reinício opcional). */
  struct PreparedUpdate
  {
    juce::File downloadedFile;
    juce::File helperScript; // .cmd para ZIP portátil; vazio para MSI/EXE já lançados
    bool alreadyLaunched = false; // true se MSI/EXE foi iniciado
    juce::String version;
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
   * Descarrega o asset para pasta temporária, extrai ZIP / prepara instalação.
   * Não reinicia a app. onProgress 0..1; onFinished na message thread.
   * Para ZIP: escreve helperScript; para MSI/EXE: alreadyLaunched pode ser true.
   */
  void downloadAndPrepare(const ReleaseInfo& info,
                          std::function<void(double progress)> onProgress,
                          std::function<void(bool ok, PreparedUpdate prepared, juce::String error)> onFinished);

  /** Lança o script de substituição do pacote portátil (após o utilizador escolher reiniciar). */
  static bool launchPreparedHelper(const juce::File& helperScript, juce::String& error);

  void cancel();

private:
  std::atomic<bool> cancelFlag { false };
  juce::ThreadPool pool { 1 };

  static juce::String stripVersionPrefix(juce::String v);
  static bool pickAsset(const juce::var& assets, ReleaseInfo& info, juce::String& error);
  static bool prepareDownloadedPackage(const juce::File& downloaded, const ReleaseInfo& info,
                                       PreparedUpdate& out, juce::String& error);
};
}

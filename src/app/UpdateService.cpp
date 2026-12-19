#include "app/UpdateService.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace cuedeck::app
{
namespace
{
juce::String githubApiLatestUrl()
{
  return "https://api.github.com/repos/"
         + juce::String(UpdateService::kOwner) + "/"
         + juce::String(UpdateService::kRepo) + "/releases/latest";
}

juce::StringArray versionParts(const juce::String& version)
{
  juce::StringArray parts;
  parts.addTokens(version, ".", "");
  while (parts.size() < 3)
    parts.add("0");
  return parts;
}

std::unique_ptr<juce::InputStream> openDownloadStream(const juce::String& urlString, juce::String& error)
{
  juce::URL url(urlString);
  auto opts = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                  .withConnectionTimeoutMs(60000)
                  .withNumRedirectsToFollow(10)
                  .withExtraHeaders("User-Agent: CueDeck-UpdateService\r\n"
                                    "Accept: */*\r\n");
  std::unique_ptr<juce::InputStream> stream(url.createInputStream(opts));
  if (stream == nullptr)
    error = cuedeck::u8s(u8"Falha ao descarregar o pacote (sem resposta do servidor).");
  return stream;
}
} // namespace

void UpdateService::logStep(const juce::String& message)
{
  cuedeck::diagnostics::DebugTrace::log(
      cuedeck::diagnostics::DebugCategory::System,
      cuedeck::u8s(u8"[Atualização] ") + message);
}

juce::String UpdateService::currentVersion()
{
#ifdef JUCE_APPLICATION_VERSION_STRING
  return juce::String(JUCE_APPLICATION_VERSION_STRING);
#else
  return "0.0.0";
#endif
}

juce::String UpdateService::stripVersionPrefix(juce::String v)
{
  v = v.trim();
  if (v.startsWithIgnoreCase("v"))
    v = v.substring(1).trim();
  const auto plus = v.indexOfChar('+');
  if (plus > 0)
    v = v.substring(0, plus);
  return v;
}

int UpdateService::compareVersions(const juce::String& aIn, const juce::String& bIn)
{
  const auto a = versionParts(stripVersionPrefix(aIn));
  const auto b = versionParts(stripVersionPrefix(bIn));
  const int n = juce::jmax(a.size(), b.size());
  for (int i = 0; i < n; ++i)
  {
    const int av = a[i].getIntValue();
    const int bv = b[i].getIntValue();
    if (av < bv) return -1;
    if (av > bv) return 1;
  }
  return 0;
}

bool UpdateService::pickMsiAsset(const juce::var& assets, ReleaseInfo& info, juce::String& error)
{
  auto* list = assets.getArray();
  if (list == nullptr || list->isEmpty())
  {
    error = cuedeck::u8s(u8"A release não tem ficheiros anexos.");
    return false;
  }

  juce::var best;
  for (const auto& item : *list)
  {
    if (! item.isObject())
      continue;
    const auto name = item.getProperty("name", {}).toString();
    if (! name.endsWithIgnoreCase(".msi"))
      continue;
    // Preferir o maior MSI se houver vários.
    if (! best.isObject()
        || (juce::int64) item.getProperty("size", 0) > (juce::int64) best.getProperty("size", 0))
      best = item;
  }

  if (! best.isObject())
  {
    error = cuedeck::u8s(u8"Esta release não inclui instalador MSI.\n"
                         u8"A atualização automática do CueDeck requer o ficheiro .msi.");
    return false;
  }

  info.assetName = best.getProperty("name", {}).toString();
  info.assetDownloadUrl = best.getProperty("browser_download_url", {}).toString();
  info.assetSize = (juce::int64) best.getProperty("size", 0);
  if (info.assetDownloadUrl.isEmpty())
  {
    error = cuedeck::u8s(u8"URL de descarga em falta no anexo MSI da release.");
    return false;
  }
  return true;
}

void UpdateService::checkForUpdates(std::function<void(bool, ReleaseInfo, juce::String)> onFinished)
{
  cancelFlag.store(false);
  logStep(cuedeck::u8s(u8"A verificar releases no GitHub (asset MSI)…"));
  pool.addJob([this, onFinished]()
  {
    ReleaseInfo info;
    juce::String error;
    bool ok = false;

    if (cancelFlag.load())
    {
      juce::MessageManager::callAsync([onFinished]()
      {
        onFinished(false, {}, cuedeck::u8s(u8"Verificação cancelada."));
      });
      return;
    }

    juce::URL url(githubApiLatestUrl());
    auto opts = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                    .withConnectionTimeoutMs(15000)
                    .withExtraHeaders("Accept: application/vnd.github+json\r\n"
                                      "User-Agent: CueDeck-UpdateService\r\n"
                                      "X-GitHub-Api-Version: 2022-11-28\r\n");

    std::unique_ptr<juce::InputStream> stream(url.createInputStream(opts));
    if (stream == nullptr)
    {
      error = cuedeck::u8s(u8"Sem ligação à API do GitHub. Verifique a rede.");
    }
    else
    {
      const auto body = stream->readEntireStreamAsString();
      juce::var root;
      const auto parse = juce::JSON::parse(body, root);
      if (parse.failed() || ! root.isObject())
      {
        error = cuedeck::u8s(u8"Resposta inválida da API do GitHub.");
      }
      else if (root.hasProperty("message") && ! root.hasProperty("tag_name"))
      {
        const auto msg = root.getProperty("message", {}).toString().trim();
        if (msg.equalsIgnoreCase("Not Found") || msg.containsIgnoreCase("Not Found"))
        {
          error = cuedeck::u8s(
              u8"Ainda não há releases publicadas neste repositório GitHub,\n"
              u8"ou o repositório está inacessível.\n\n"
              u8"Abra a página de releases para confirmar, ou publique uma release.");
          info.htmlUrl = "https://github.com/"
                         + juce::String(UpdateService::kOwner) + "/"
                         + juce::String(UpdateService::kRepo) + "/releases";
        }
        else if (msg.isNotEmpty())
          error = cuedeck::u8s(u8"GitHub: ") + msg;
        else
          error = cuedeck::u8s(u8"A API do GitHub não devolveu uma release.");
      }
      else
      {
        info.tagName = root.getProperty("tag_name", {}).toString();
        info.version = stripVersionPrefix(info.tagName);
        info.name = root.getProperty("name", info.tagName).toString();
        info.body = root.getProperty("body", {}).toString();
        info.htmlUrl = root.getProperty("html_url", {}).toString();
        info.newerThanCurrent = compareVersions(info.version, currentVersion()) > 0;
        if (info.version.isEmpty())
        {
          error = cuedeck::u8s(u8"A release não indica versão (tag_name).");
        }
        else
        {
          juce::String assetError;
          if (! pickMsiAsset(root.getProperty("assets", juce::var()), info, assetError))
          {
            // Release válida, mas sem MSI — ainda reportamos ok para mostrar a versão,
            // sem URL de descarga automática.
            info.assetName.clear();
            info.assetDownloadUrl.clear();
            info.assetSize = 0;
            logStep(assetError);
          }
          ok = true;
        }
      }
    }

    juce::MessageManager::callAsync([onFinished, ok, info, error]()
    {
      if (ok)
        logStep(cuedeck::u8s(u8"Release encontrada: ")
                + (info.tagName.isNotEmpty() ? info.tagName : cuedeck::u8s(u8"(sem tag)"))
                + (info.assetName.isNotEmpty()
                     ? (cuedeck::u8s(u8" · MSI: ") + info.assetName)
                     : cuedeck::u8s(u8" · (sem MSI)"))
                + (info.newerThanCurrent ? cuedeck::u8s(u8" (mais recente)")
                                         : cuedeck::u8s(u8" (já atualizado)")));
      else
        logStep(cuedeck::u8s(u8"Verificação falhou: ") + error);
      onFinished(ok, info, error);
    });
  });
}

bool UpdateService::prepareMsiPackage(const juce::File& downloaded, const ReleaseInfo& info,
                                      PreparedUpdate& out, juce::String& error)
{
  out.downloadedFile = downloaded;
  out.version = info.version;
  out.helperScript = {};
  out.alreadyLaunched = false;

  if (! downloaded.getFileExtension().equalsIgnoreCase(".msi"))
  {
    error = cuedeck::u8s(u8"A atualização automática só aceita instaladores MSI.");
    return false;
  }

  const auto workDir = AppPaths::tempDirectory()
                           .getChildFile("CueDeck-update-msi-" + info.version);
  workDir.createDirectory();

  // Após MSI per-machine o EXE fica em Program Files\CueDeck (não na pasta portátil).
  const auto restartPath = juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory)
                               .getChildFile("CueDeck")
                               .getChildFile("CueDeck.exe")
                               .getFullPathName();

  const auto helper = workDir.getChildFile("aplicar-msi.cmd");
  // Script destacado: UAC via PowerShell Start-Process -Verb RunAs -Wait; depois reinício opcional.
  // Continua mesmo se o CueDeck já tiver fechado. AppData NÃO é tocado pelo MSI.
  const auto msiPath = downloaded.getFullPathName();
  const auto msiPs = msiPath.replace("'", "''"); // escape PowerShell single-quoted string
  const auto scriptFixed =
      "@echo off\r\n"
      "setlocal EnableExtensions\r\n"
      "chcp 65001 >nul\r\n"
      "set \"RESTART=%~1\"\r\n"
      "if \"%RESTART%\"==\"\" set \"RESTART=1\"\r\n"
      "set \"EXE=" + restartPath + "\"\r\n"
      "set \"LOG=%TEMP%\\CueDeck-update.log\"\r\n"
      "echo [%date% %time%] A aguardar encerramento do CueDeck...>>\"%LOG%\"\r\n"
      ":waitloop\r\n"
      "tasklist /FI \"IMAGENAME eq CueDeck.exe\" 2>nul | find /I \"CueDeck.exe\" >nul\r\n"
      "if not errorlevel 1 (\r\n"
      "  timeout /t 1 /nobreak >nul\r\n"
      "  goto waitloop\r\n"
      ")\r\n"
      "echo [%date% %time%] A instalar MSI /passive /norestart (UAC)...>>\"%LOG%\"\r\n"
      "powershell -NoProfile -ExecutionPolicy Bypass -Command ^\r\n"
      "  \"$msi = '" + msiPs + "'; \"^\r\n"
      "  \"Start-Process -FilePath 'msiexec.exe' -ArgumentList @('/i', $msi, '/passive', '/norestart') \"^\r\n"
      "  \"-Verb RunAs -Wait\"\r\n"
      "set \"RC=%ERRORLEVEL%\"\r\n"
      "echo [%date% %time%] msiexec terminou RC=%RC%>>\"%LOG%\"\r\n"
      "if \"%RESTART%\"==\"1\" (\r\n"
      "  echo [%date% %time%] A reiniciar CueDeck...>>\"%LOG%\"\r\n"
      "  timeout /t 2 /nobreak >nul\r\n"
      "  if exist \"%ProgramFiles%\\CueDeck\\CueDeck.exe\" ("
      "start \"\" \"%ProgramFiles%\\CueDeck\\CueDeck.exe\""
      ") else if exist \"%EXE%\" (start \"\" \"%EXE%\")\r\n"
      ") else (\r\n"
      "  echo [%date% %time%] Reinicio omitido.>>\"%LOG%\"\r\n"
      ")\r\n"
      "del \"%~f0\"\r\n";

  if (! helper.replaceWithText(scriptFixed))
  {
    error = cuedeck::u8s(u8"Não foi possível criar o script de instalação MSI.");
    return false;
  }

  logStep(cuedeck::u8s(u8"Script MSI preparado (UAC + reinício opcional)."));
  out.helperScript = helper;
  return true;
}

bool UpdateService::launchPreparedHelper(const juce::File& helperScript, bool restartAfter,
                                         juce::String& error)
{
  if (! helperScript.existsAsFile())
  {
    error = cuedeck::u8s(u8"Script de atualização em falta.");
    return false;
  }

  const juce::String args =
      "/c start \"CueDeckUpdate\" /min \"" + helperScript.getFullPathName() + "\" "
      + (restartAfter ? "1" : "0");

  logStep(cuedeck::u8s(u8"A lançar instalador MSI destacado (reinício=")
          + (restartAfter ? "sim" : cuedeck::u8s(u8"não")) + cuedeck::u8s(u8")…"));

  if (! juce::Process::openDocument("cmd.exe", args))
  {
    helperScript.getParentDirectory().revealToUser();
    error = cuedeck::u8s(u8"Não foi possível lançar o instalador MSI. Pasta aberta.");
    logStep(error);
    return false;
  }

  logStep(cuedeck::u8s(u8"Instalador lançado — a app pode fechar; o MSI continua com UAC."));
  return true;
}

void UpdateService::downloadAndPrepare(const ReleaseInfo& info,
                                       std::function<void(double)> onProgress,
                                       std::function<void(bool, PreparedUpdate, juce::String)> onFinished)
{
  cancelFlag.store(false);
  busy.store(true);
  logStep(cuedeck::u8s(u8"Descarga MSI iniciada: ")
          + (info.assetName.isNotEmpty() ? info.assetName : info.assetDownloadUrl));

  pool.addJob([this, info, onProgress, onFinished]()
  {
    juce::String error;
    PreparedUpdate prepared;
    bool ok = false;
    int lastLoggedPct = -1;

    if (info.assetDownloadUrl.isEmpty())
    {
      error = cuedeck::u8s(u8"URL de descarga MSI em falta.");
    }
    else if (! info.assetName.endsWithIgnoreCase(".msi")
             && ! info.assetDownloadUrl.containsIgnoreCase(".msi"))
    {
      error = cuedeck::u8s(u8"A atualização automática só descarrega instaladores MSI.");
    }
    else
    {
      const auto tempRoot = AppPaths::ensureDirectory(AppPaths::tempDirectory());
      auto fileName = info.assetName;
      if (! fileName.endsWithIgnoreCase(".msi"))
        fileName = "CueDeck-update.msi";
      const auto temp = tempRoot.getChildFile("CueDeck-" + fileName);
      temp.deleteFile();

      std::unique_ptr<juce::InputStream> in(openDownloadStream(info.assetDownloadUrl, error));
      if (in != nullptr)
      {
        juce::FileOutputStream out(temp);
        if (! out.openedOk())
        {
          error = cuedeck::u8s(u8"Não foi possível criar o ficheiro temporário do MSI.");
        }
        else
        {
          const auto total = info.assetSize > 0 ? (juce::int64) info.assetSize
                                                : (juce::int64) in->getTotalLength();
          juce::HeapBlock<char> buffer(64 * 1024);
          juce::int64 written = 0;
          while (! in->isExhausted() && ! cancelFlag.load())
          {
            const auto n = in->read(buffer.getData(), 64 * 1024);
            if (n <= 0)
              break;
            out.write(buffer.getData(), (size_t) n);
            written += n;
            if (onProgress && total > 0)
            {
              const double p = juce::jlimit(0.0, 1.0, (double) written / (double) total);
              const int pct = (int) std::round(p * 100.0);
              if (pct != lastLoggedPct && (pct % 10 == 0 || pct == 100))
              {
                lastLoggedPct = pct;
                juce::MessageManager::callAsync([pct]()
                {
                  logStep(cuedeck::u8s(u8"Progresso da descarga: ") + juce::String(pct) + "%");
                });
              }
              juce::MessageManager::callAsync([onProgress, p]() { onProgress(p); });
            }
          }
          out.flush();

          if (cancelFlag.load())
          {
            temp.deleteFile();
            error = cuedeck::u8s(u8"Descarga cancelada.");
            logStep(error);
          }
          else if (! temp.existsAsFile() || temp.getSize() <= 0)
          {
            error = cuedeck::u8s(u8"Ficheiro MSI em falta após a descarga.");
          }
          else
          {
            if (onProgress)
              juce::MessageManager::callAsync([onProgress]() { onProgress(1.0); });
            logStep(cuedeck::u8s(u8"Descarga MSI concluída (")
                    + juce::String(temp.getSize()) + cuedeck::u8s(u8" bytes). A preparar…"));
            ok = prepareMsiPackage(temp, info, prepared, error);
            if (! ok && error.isEmpty())
              error = cuedeck::u8s(u8"Preparação do MSI não concluída.");
            if (ok)
              logStep(cuedeck::u8s(u8"Preparação MSI concluída."));
            else
              logStep(cuedeck::u8s(u8"Preparação MSI falhou: ") + error);
          }
        }
      }
      else
      {
        logStep(cuedeck::u8s(u8"Falha ao abrir stream de descarga: ") + error);
      }
    }

    juce::MessageManager::callAsync([this, onFinished, ok, prepared, error]()
    {
      busy.store(false);
      onFinished(ok, prepared, error);
    });
  });
}

void UpdateService::cancel()
{
  cancelFlag.store(true);
  logStep(cuedeck::u8s(u8"Cancelamento pedido pelo utilizador."));
}
}

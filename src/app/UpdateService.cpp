#include "app/UpdateService.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

#include <juce_gui_basics/juce_gui_basics.h>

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

/** Descarga com redirects (GitHub → CDN). */
std::unique_ptr<juce::InputStream> openDownloadStream(const juce::String& urlString, juce::String& error)
{
  juce::URL url(urlString);
  // browser_download_url público: Accept genérico; octet-stream na API de assets exige token.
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
  // SemVer com +meta (ex. 0.9.0+1) — comparar só a base.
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

bool UpdateService::pickAsset(const juce::var& assets, ReleaseInfo& info, juce::String& error)
{
  auto* list = assets.getArray();
  if (list == nullptr || list->isEmpty())
  {
    error = cuedeck::u8s(u8"A release não tem ficheiros anexos.");
    return false;
  }

  auto scoreName = [](const juce::String& name) -> int
  {
    const auto lower = name.toLowerCase();
    if (lower.endsWith(".msi")) return 100;
    if (lower.contains("portable") && (lower.endsWith(".zip") || lower.endsWith(".7z"))) return 90;
    if (lower.endsWith(".zip")) return 70;
    if (lower.endsWith(".exe")) return 40;
    return 0;
  };

  int bestScore = -1;
  juce::var best;
  for (const auto& item : *list)
  {
    if (! item.isObject())
      continue;
    const auto name = item.getProperty("name", {}).toString();
    const int score = scoreName(name);
    if (score > bestScore)
    {
      bestScore = score;
      best = item;
    }
  }

  if (bestScore <= 0 || ! best.isObject())
  {
    error = cuedeck::u8s(u8"Não foi encontrado um instalador ou pacote portátil nesta release.");
    return false;
  }

  info.assetName = best.getProperty("name", {}).toString();
  info.assetDownloadUrl = best.getProperty("browser_download_url", {}).toString();
  info.assetSize = (juce::int64) best.getProperty("size", 0);
  if (info.assetDownloadUrl.isEmpty())
  {
    error = cuedeck::u8s(u8"URL de descarga em falta no anexo da release.");
    return false;
  }
  return true;
}

void UpdateService::checkForUpdates(std::function<void(bool, ReleaseInfo, juce::String)> onFinished)
{
  cancelFlag.store(false);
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
          if (! pickAsset(root.getProperty("assets", juce::var()), info, assetError))
          {
            info.assetName.clear();
            info.assetDownloadUrl.clear();
            info.assetSize = 0;
          }
          ok = true;
        }
      }
    }

    juce::MessageManager::callAsync([onFinished, ok, info, error]()
    {
      onFinished(ok, info, error);
    });
  });
}

bool UpdateService::prepareDownloadedPackage(const juce::File& downloaded, const ReleaseInfo& info,
                                             PreparedUpdate& out, juce::String& error)
{
  out.downloadedFile = downloaded;
  out.version = info.version;
  out.helperScript = {};
  out.alreadyLaunched = false;

  const auto lower = downloaded.getFileExtension().toLowerCase();
  if (lower == ".msi")
  {
    juce::StringArray args;
    args.add("/i");
    args.add(downloaded.getFullPathName());
    if (! juce::Process::openDocument("msiexec", args.joinIntoString(" "))
        && ! downloaded.startAsProcess())
    {
      error = cuedeck::u8s(u8"Não foi possível iniciar o instalador MSI.");
      return false;
    }
    out.alreadyLaunched = true;
    return true;
  }

  if (lower == ".exe")
  {
    if (! downloaded.startAsProcess())
    {
      error = cuedeck::u8s(u8"Não foi possível iniciar o instalador.");
      return false;
    }
    out.alreadyLaunched = true;
    return true;
  }

  // ZIP portátil → extrair + script de substituição (reinício opcional na UI).
  const auto destDir = AppPaths::tempDirectory()
                           .getChildFile("CueDeck-update-" + info.version);
  destDir.deleteRecursively();
  if (! destDir.createDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar a pasta temporária de atualização.");
    return false;
  }

  juce::ZipFile zip(downloaded);
  if (zip.getNumEntries() <= 0)
  {
    error = cuedeck::u8s(u8"O pacote ZIP está vazio ou inválido.");
    return false;
  }

  const auto result = zip.uncompressTo(destDir);
  if (result.failed())
  {
    error = cuedeck::u8s(u8"Falha ao extrair o pacote: ") + result.getErrorMessage();
    return false;
  }

  // Se o ZIP tiver uma única pasta raiz, usar essa como origem do xcopy.
  juce::File copyFrom = destDir;
  {
    juce::Array<juce::File> children;
    destDir.findChildFiles(children, juce::File::findFilesAndDirectories, false);
    juce::Array<juce::File> dirs;
    for (const auto& c : children)
      if (c.isDirectory() && c.getFileName() != "__MACOSX")
        dirs.add(c);
    if (dirs.size() == 1 && destDir.getChildFile("CueDeck.exe").existsAsFile() == false)
      copyFrom = dirs.getFirst();
  }

  const auto appDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                          .getParentDirectory();
  const auto helper = destDir.getChildFile("aplicar-atualizacao.cmd");
  const auto script =
      "@echo off\r\n"
      "chcp 65001 >nul\r\n"
      "echo A aguardar o encerramento do CueDeck...\r\n"
      "timeout /t 2 /nobreak >nul\r\n"
      "xcopy /E /Y /I \"" + copyFrom.getFullPathName() + "\\*\" \""
      + appDir.getFullPathName() + "\\\"\r\n"
      "start \"\" \"" + appDir.getChildFile("CueDeck.exe").getFullPathName() + "\"\r\n"
      "del \"%~f0\"\r\n";

  if (! helper.replaceWithText(script))
  {
    destDir.revealToUser();
    error = cuedeck::u8s(u8"Pacote extraído. Copie manualmente para a pasta da aplicação e reinicie.");
    return false;
  }

  out.helperScript = helper;
  return true;
}

bool UpdateService::launchPreparedHelper(const juce::File& helperScript, juce::String& error)
{
  if (! helperScript.existsAsFile())
  {
    error = cuedeck::u8s(u8"Script de atualização em falta.");
    return false;
  }

  juce::StringArray cmdArgs;
  cmdArgs.add("/c");
  cmdArgs.add(helperScript.getFullPathName());
  if (! juce::Process::openDocument("cmd.exe", cmdArgs.joinIntoString(" ")))
  {
    helperScript.getParentDirectory().revealToUser();
    error = cuedeck::u8s(u8"Não foi possível lançar o script de atualização. Pasta aberta.");
    return false;
  }
  return true;
}

void UpdateService::downloadAndPrepare(const ReleaseInfo& info,
                                       std::function<void(double)> onProgress,
                                       std::function<void(bool, PreparedUpdate, juce::String)> onFinished)
{
  cancelFlag.store(false);
  pool.addJob([this, info, onProgress, onFinished]()
  {
    juce::String error;
    PreparedUpdate prepared;
    bool ok = false;

    if (info.assetDownloadUrl.isEmpty())
    {
      error = cuedeck::u8s(u8"URL de descarga em falta.");
    }
    else
    {
      const auto tempRoot = AppPaths::ensureDirectory(AppPaths::tempDirectory());
      const auto temp = tempRoot.getChildFile("CueDeck-" + info.assetName);
      temp.deleteFile();

      std::unique_ptr<juce::InputStream> in(openDownloadStream(info.assetDownloadUrl, error));
      if (in != nullptr)
      {
        juce::FileOutputStream out(temp);
        if (! out.openedOk())
        {
          error = cuedeck::u8s(u8"Não foi possível criar o ficheiro temporário.");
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
              juce::MessageManager::callAsync([onProgress, p]() { onProgress(p); });
            }
          }
          out.flush();

          if (cancelFlag.load())
          {
            temp.deleteFile();
            error = cuedeck::u8s(u8"Descarga cancelada.");
          }
          else if (! temp.existsAsFile() || temp.getSize() <= 0)
          {
            error = cuedeck::u8s(u8"Ficheiro de atualização em falta após a descarga.");
          }
          else
          {
            if (onProgress)
              juce::MessageManager::callAsync([onProgress]() { onProgress(1.0); });
            ok = prepareDownloadedPackage(temp, info, prepared, error);
            if (! ok && error.isEmpty())
              error = cuedeck::u8s(u8"Preparação da atualização não concluída.");
          }
        }
      }
    }

    juce::MessageManager::callAsync([onFinished, ok, prepared, error]()
    {
      onFinished(ok, prepared, error);
    });
  });
}

void UpdateService::cancel()
{
  cancelFlag.store(true);
}
}

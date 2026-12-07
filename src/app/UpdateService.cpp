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
      else if (root.hasProperty("message")
               && ! root.hasProperty("tag_name"))
      {
        // GitHub devolve "Not Found" (404) sem releases / repo inacessível.
        const auto msg = root.getProperty("message", {}).toString().trim();
        if (msg.equalsIgnoreCase("Not Found") || msg.containsIgnoreCase("Not Found"))
        {
          // Mensagem amigável (evita mostrar o "Not Found" cru da API).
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
          // A verificação de versão não depende de anexos; o asset só é preciso para instalar.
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

bool UpdateService::launchInstaller(const juce::File& downloaded, const ReleaseInfo& info, juce::String& error)
{
  const auto lower = downloaded.getFileExtension().toLowerCase();
  if (lower == ".msi")
  {
    juce::StringArray args;
    args.add("/i");
    args.add(downloaded.getFullPathName());
    if (! juce::Process::openDocument("msiexec", args.joinIntoString(" ")))
    {
      // Fallback: abrir o MSI com o associador do Windows.
      if (! downloaded.startAsProcess())
      {
        error = cuedeck::u8s(u8"Não foi possível iniciar o instalador MSI.");
        return false;
      }
    }
    return true;
  }

  if (lower == ".exe")
  {
    if (! downloaded.startAsProcess())
    {
      error = cuedeck::u8s(u8"Não foi possível iniciar o instalador.");
      return false;
    }
    return true;
  }

  // ZIP / portátil: extrair sob Local\CueDeck\temp e pedir substituição após fechar.
  const auto destDir = AppPaths::tempDirectory()
                           .getChildFile("CueDeck-update-" + info.version);
  destDir.deleteRecursively();
  destDir.createDirectory();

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

  const auto appDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                          .getParentDirectory();
  const auto helper = destDir.getChildFile("aplicar-atualizacao.cmd");
  const auto script =
      "@echo off\r\n"
      "echo A aguardar o encerramento do CueDeck...\r\n"
      "timeout /t 2 /nobreak >nul\r\n"
      "xcopy /E /Y /I \"" + destDir.getFullPathName() + "\\*\" \""
      + appDir.getFullPathName() + "\\\"\r\n"
      "start \"\" \"" + appDir.getChildFile("CueDeck.exe").getFullPathName() + "\"\r\n"
      "del \"%~f0\"\r\n";

  if (! helper.replaceWithText(script))
  {
    // Se o script falhar, abrir a pasta extraída para cópia manual.
    destDir.revealToUser();
    error = cuedeck::u8s(u8"Pacote extraído. Copie manualmente para a pasta da aplicação e reinicie.");
    return false;
  }

  juce::StringArray cmdArgs;
  cmdArgs.add("/c");
  cmdArgs.add(helper.getFullPathName());
  if (! juce::Process::openDocument("cmd.exe", cmdArgs.joinIntoString(" ")))
  {
    destDir.revealToUser();
    error = cuedeck::u8s(u8"Não foi possível lançar o script de atualização. Pasta aberta.");
    return false;
  }

  juce::ignoreUnused(info);
  return true;
}

void UpdateService::downloadAndInstall(const ReleaseInfo& info,
                                       std::function<void(double)> onProgress,
                                       std::function<void(bool, juce::String)> onFinished)
{
  cancelFlag.store(false);
  pool.addJob([this, info, onProgress, onFinished]()
  {
    juce::String error;
    bool ok = false;

    if (info.assetDownloadUrl.isEmpty())
    {
      error = cuedeck::u8s(u8"URL de descarga em falta.");
    }
    else
    {
      const auto temp = AppPaths::tempDirectory()
                            .getChildFile("CueDeck-" + info.assetName);
      temp.deleteFile();

      juce::URL url(info.assetDownloadUrl);
      auto opts = juce::URL::InputStreamOptions(juce::URL::ParameterHandling::inAddress)
                      .withConnectionTimeoutMs(30000)
                      .withExtraHeaders("User-Agent: CueDeck-UpdateService\r\n"
                                        "Accept: application/octet-stream\r\n");

      std::unique_ptr<juce::InputStream> in(url.createInputStream(opts));
      if (in == nullptr)
      {
        error = cuedeck::u8s(u8"Falha ao descarregar o pacote.");
      }
      else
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
            ok = launchInstaller(temp, info, error);
            if (! ok && error.isEmpty())
              error = cuedeck::u8s(u8"Instalação não iniciada.");
          }
        }
      }
    }

    juce::MessageManager::callAsync([onFinished, ok, error]()
    {
      onFinished(ok, error);
    });
  });
}

void UpdateService::cancel()
{
  cancelFlag.store(true);
}
}

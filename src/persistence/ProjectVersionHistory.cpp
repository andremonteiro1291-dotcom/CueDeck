#include "persistence/ProjectVersionHistory.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

#include <algorithm>

namespace cuedeck::persistence
{
namespace
{
juce::String projectKey(const juce::File& projectFile)
{
  const auto path = projectFile.getFullPathName().toLowerCase();
  return juce::String::toHexString(path.hashCode64()).trimCharactersAtStart("-");
}
}

juce::File ProjectVersionHistory::historyDirectoryFor(const juce::File& projectFile)
{
  return cuedeck::app::AppPaths::ensureDirectory(
    cuedeck::app::AppPaths::localRoot()
      .getChildFile("history")
      .getChildFile(projectKey(projectFile)));
}

std::vector<ProjectVersionHistory::Entry> ProjectVersionHistory::list(const juce::File& projectFile)
{
  std::vector<Entry> entries;
  if (projectFile.getFullPathName().isEmpty())
    return entries;

  const auto dir = historyDirectoryFor(projectFile);
  if (! dir.isDirectory())
    return entries;

  for (const auto& f : dir.findChildFiles(juce::File::findFiles, false, "*.cuedeck;*.json"))
  {
    Entry e;
    e.file = f;
    e.savedAt = f.getLastModificationTime();
    e.label = e.savedAt.formatted("%Y-%m-%d %H:%M:%S");
    entries.push_back(std::move(e));
  }

  std::sort(entries.begin(), entries.end(),
            [](const Entry& a, const Entry& b) { return a.savedAt > b.savedAt; });

  if ((int) entries.size() > kMaxVersions)
    entries.resize((size_t) kMaxVersions);
  return entries;
}

bool ProjectVersionHistory::pushSnapshot(const juce::File& projectFile, juce::String& error)
{
  if (! projectFile.existsAsFile())
  {
    error = cuedeck::u8s(u8"Sem ficheiro de projecto para o histórico.");
    return false;
  }

  const auto dir = historyDirectoryFor(projectFile);
  if (! dir.isDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar a pasta de histórico.");
    return false;
  }

  const auto stamp = juce::Time::getCurrentTime().formatted("%Y%m%d-%H%M%S");
  const auto dest = dir.getChildFile("v-" + stamp + ".cuedeck");
  if (! projectFile.copyFileTo(dest))
  {
    error = cuedeck::u8s(u8"Falha ao copiar versão para o histórico.");
    return false;
  }

  // FIFO: manter só as kMaxVersions mais recentes.
  auto entries = list(projectFile);
  // list já inclui dest; se > 10, apagar as mais antigas.
  if ((int) entries.size() > kMaxVersions)
  {
    for (int i = kMaxVersions; i < (int) entries.size(); ++i)
      entries[(size_t) i].file.deleteFile();
  }

  // Segurança extra: se list ficou truncado, varrer ficheiros órfãos.
  auto all = dir.findChildFiles(juce::File::findFiles, false, "*.cuedeck;*.json");
  std::sort(all.begin(), all.end(),
            [](const juce::File& a, const juce::File& b)
            { return a.getLastModificationTime() > b.getLastModificationTime(); });
  for (int i = kMaxVersions; i < all.size(); ++i)
    all.getReference(i).deleteFile();

  error.clear();
  return true;
}

bool ProjectVersionHistory::restoreEntry(const juce::File& projectFile,
                                         const juce::File& historyEntry,
                                         juce::String& error)
{
  if (! historyEntry.existsAsFile())
  {
    error = cuedeck::u8s(u8"Versão de histórico em falta.");
    return false;
  }
  if (projectFile.getFullPathName().isEmpty())
  {
    error = cuedeck::u8s(u8"Caminho do projecto inválido.");
    return false;
  }

  // Antes de sobrescrever, preservar o estado actual no histórico (se existir).
  if (projectFile.existsAsFile())
  {
    juce::String pushError;
    pushSnapshot(projectFile, pushError); // melhor esforço
  }

  if (! historyEntry.copyFileTo(projectFile))
  {
    error = cuedeck::u8s(u8"Não foi possível restaurar a versão escolhida.");
    return false;
  }

  error.clear();
  return true;
}
}

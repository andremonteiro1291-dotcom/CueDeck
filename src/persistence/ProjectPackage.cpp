#include "persistence/ProjectPackage.h"
#include "app/Utf8.h"
#include "media/MediaLibrary.h"
#include "media/PathSafety.h"

#include <map>

namespace cuedeck::persistence
{
namespace
{
bool isAudioCueType(const juce::String& type)
{
  const auto t = type.trim();
  return t.equalsIgnoreCase("Audio") || t.equalsIgnoreCase(cuedeck::u8s(u8"Áudio"));
}

juce::File uniqueMediaDest(const juce::File& mediaDir, const juce::String& fileName)
{
  auto safe = cuedeck::media::sanitizeFileName(fileName);
  auto dest = mediaDir.getChildFile(safe);
  if (! dest.existsAsFile())
    return dest;

  const auto stem = juce::File(safe).getFileNameWithoutExtension();
  const auto ext = juce::File(safe).getFileExtension();
  for (int i = 2; i < 10000; ++i)
  {
    dest = mediaDir.getChildFile(stem + "-" + juce::String(i) + ext);
    if (! dest.existsAsFile())
      return dest;
  }
  return mediaDir.getChildFile(stem + "-" + juce::Uuid().toDashedString() + ext);
}
}

juce::File ProjectPackage::withProjectExtension(juce::File file)
{
  if (file.hasFileExtension(".cuedeck") || file.hasFileExtension(".json"))
    return file;
  return file.withFileExtension("cuedeck");
}

std::vector<PackagedMediaRef> ProjectPackage::collectAudioRefs(const Project& project,
                                                              const juce::File& projectDir)
{
  cuedeck::media::MediaLibrary::ScopedProjectRoot root(projectDir);
  std::vector<PackagedMediaRef> refs;
  for (const auto& cue : project.cues)
  {
    if (! isAudioCueType(cue.type) || cue.mediaPath.isEmpty())
      continue;
    PackagedMediaRef ref;
    ref.sourcePathStored = cue.mediaPath;
    ref.sourceFile = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
    ref.cueOrPadLabel = cue.number.isNotEmpty() ? cue.number : cue.name;
    refs.push_back(std::move(ref));
  }
  return refs;
}

std::vector<MissingMediaEntry> ProjectPackage::listMissingAudio(const Project& project,
                                                               const juce::File& projectDir)
{
  cuedeck::media::MediaLibrary::ScopedProjectRoot root(projectDir);
  std::vector<MissingMediaEntry> missing;
  for (const auto& cue : project.cues)
  {
    if (! isAudioCueType(cue.type) || cue.mediaPath.isEmpty())
      continue;
    const auto file = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
    if (file.existsAsFile())
      continue;
    MissingMediaEntry m;
    m.ownerKind = "cue";
    m.ownerId = cue.id;
    m.label = (cue.number.isNotEmpty() ? cue.number + cuedeck::u8s(u8" — ") : juce::String())
              + (cue.name.isNotEmpty() ? cue.name : cue.mediaPath);
    m.storedPath = cue.mediaPath;
    missing.push_back(std::move(m));
  }
  return missing;
}

bool ProjectPackage::saveProjectOnly(ProjectStore& store,
                                     const juce::File& projectFile,
                                     juce::String& error)
{
  const auto file = withProjectExtension(projectFile);
  return store.saveToFile(file, error);
}

bool ProjectPackage::saveProjectWithLibrary(ProjectStore& store,
                                            const juce::File& packageRootOrFile,
                                            PackageResult& result,
                                            juce::String& error)
{
  result = {};
  auto projectFile = packageRootOrFile;
  juce::File packageFolder;

  if (packageRootOrFile.hasFileExtension(".cuedeck")
      || packageRootOrFile.hasFileExtension(".json")
      || packageRootOrFile.getFileExtension().isNotEmpty())
  {
    packageFolder = packageRootOrFile.getParentDirectory()
                      .getChildFile(packageRootOrFile.getFileNameWithoutExtension());
    projectFile = packageFolder.getChildFile(
      withProjectExtension(juce::File(packageRootOrFile.getFileName())).getFileName());
  }
  else
  {
    packageFolder = packageRootOrFile;
    const auto name = packageFolder.getFileName().isNotEmpty()
                        ? packageFolder.getFileName()
                        : "CueDeckProject";
    projectFile = packageFolder.getChildFile(name + kProjectExtension);
  }

  if (! packageFolder.createDirectory() && ! packageFolder.isDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar a pasta do pacote.");
    return false;
  }

  const auto mediaDir = packageFolder.getChildFile(kMediaFolderName);
  if (! mediaDir.createDirectory() && ! mediaDir.isDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar a pasta media/.");
    return false;
  }

  auto& project = store.getProjectMutable();
  std::map<juce::String, juce::String> copiedBySourceKey;
  int copied = 0;
  int skipped = 0;

  for (auto& cue : project.cues)
  {
    if (! isAudioCueType(cue.type) || cue.mediaPath.isEmpty())
      continue;

    const auto source = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
    if (! source.existsAsFile())
    {
      ++skipped;
      result.notes.add(cuedeck::u8s(u8"Em falta (não copiado): ") + cue.mediaPath);
      continue;
    }

    const auto key = source.getFullPathName();
    auto it = copiedBySourceKey.find(key);
    juce::String relative;
    if (it != copiedBySourceKey.end())
    {
      relative = it->second;
    }
    else
    {
      const auto dest = uniqueMediaDest(mediaDir, source.getFileName());
      if (! source.copyFileTo(dest))
      {
        error = cuedeck::u8s(u8"Falha ao copiar media: ") + source.getFileName();
        return false;
      }
      relative = juce::String(kMediaFolderName) + "/" + dest.getFileName();
      relative = relative.replaceCharacter('\\', '/');
      copiedBySourceKey[key] = relative;
      ++copied;
      result.notes.add(cuedeck::u8s(u8"Copiado: ") + relative);
    }
    cue.mediaPath = relative;
  }

  if (! store.saveToFile(projectFile, error))
    return false;

  result.projectFile = projectFile;
  result.packageFolder = packageFolder;
  result.copiedFiles = copied;
  result.skippedMissing = skipped;
  return true;
}

bool ProjectPackage::saveProjectWithLibraryZip(ProjectStore& store,
                                               const juce::File& packageRootOrFile,
                                               PackageResult& result,
                                               juce::File& zipFile,
                                               juce::String& error)
{
  if (! saveProjectWithLibrary(store, packageRootOrFile, result, error))
    return false;

  zipFile = result.packageFolder.getSiblingFile(result.packageFolder.getFileName() + ".zip");
  zipFile.deleteFile();

  juce::ZipFile::Builder builder;
  for (const auto& f : result.packageFolder.findChildFiles(juce::File::findFiles, true))
  {
    const auto entryName = f.getRelativePathFrom(result.packageFolder).replaceCharacter('\\', '/');
    builder.addFile(f, 9, entryName);
  }

  juce::TemporaryFile temp(zipFile);
  {
    juce::FileOutputStream stream(temp.getFile());
    if (! stream.openedOk())
    {
      error = cuedeck::u8s(u8"Não foi possível criar o ZIP.");
      return false;
    }
    if (! builder.writeToStream(stream, nullptr))
    {
      error = cuedeck::u8s(u8"Falha ao escrever o ZIP do pacote.");
      return false;
    }
  }

  if (! temp.overwriteTargetFileWithTemporary())
  {
    error = cuedeck::u8s(u8"Não foi possível finalizar o ZIP.");
    return false;
  }

  result.notes.add(cuedeck::u8s(u8"ZIP: ") + zipFile.getFullPathName());
  return true;
}

bool ProjectPackage::replaceCueMediaPath(Project& project,
                                         const juce::String& cueId,
                                         const juce::File& replacement,
                                         juce::String& error)
{
  if (! replacement.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro de substituição inválido.");
    return false;
  }

  for (auto& cue : project.cues)
  {
    if (cue.id != cueId)
      continue;
    if (! isAudioCueType(cue.type))
    {
      error = cuedeck::u8s(u8"A cue não é de áudio.");
      return false;
    }
    cue.mediaPath = replacement.getFullPathName();
    error.clear();
    return true;
  }

  error = cuedeck::u8s(u8"Cue não encontrada.");
  return false;
}
}

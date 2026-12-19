#include "media/MediaImporter.h"
#include "media/PathSafety.h"
#include "app/Utf8.h"

namespace cuedeck::media
{
juce::StringArray MediaImporter::supportedExtensions()
{
  // Atribuição/cópia: formatos comuns de áudio e contentores multimédia.
  // A descodificação no motor pode ser um subconjunto (WAV/AIFF/FLAC/MP3/OGG).
  return { "wav", "wave", "aiff", "aif", "flac", "mp3", "ogg", "oga",
           "m4a", "mp4", "aac", "wma", "caf" };
}

bool MediaImporter::isSupportedExtension(const juce::String& extension)
{
  const auto e = extension.trimCharactersAtStart(".").toLowerCase();
  return supportedExtensions().contains(e);
}

juce::String MediaImporter::fileChooserWildcard()
{
  juce::StringArray parts;
  for (const auto& ext : supportedExtensions())
    parts.add("*." + ext);
  return parts.joinIntoString(";");
}

bool MediaImporter::importFile(const juce::File& source,
                               const juce::File& projectMediaDir,
                               juce::String& relativeOut,
                               juce::String& error,
                               juce::File* absoluteOut,
                               bool moveInsteadOfCopy)
{
  relativeOut.clear();
  if (absoluteOut != nullptr)
    *absoluteOut = {};

  if (! source.existsAsFile())
  {
    error = "Ficheiro de origem inexistente.";
    return false;
  }

  if (! isSupportedExtension(source.getFileExtension()))
  {
    error = cuedeck::u8s(u8"Extensão não suportada (wav/aiff/flac/mp3/ogg/mp4/m4a/…).");
    return false;
  }

  const bool useProjectDir = projectMediaDir.getFullPathName().isNotEmpty();
  juce::File destDir = useProjectDir
                         ? projectMediaDir
                         : juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo/imported");

  if (! destDir.createDirectory() && ! destDir.isDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar a pasta de média.");
    return false;
  }

  const auto safeName = sanitizeFileName(source.getFileName());
  if (! isSafeFileName(safeName))
  {
    error = cuedeck::u8s(u8"Nome de ficheiro de média inválido.");
    return false;
  }

  auto dest = destDir.getChildFile(safeName);
  if (dest.existsAsFile())
    dest = destDir.getNonexistentSibling();

  bool placed = false;
  if (moveInsteadOfCopy)
  {
    placed = source.moveFileTo(dest);
    if (! placed)
    {
      // Discos diferentes: copiar e apagar a origem.
      placed = source.copyFileTo(dest) && source.deleteFile();
    }
  }
  else
  {
    placed = source.copyFileTo(dest);
  }

  if (! placed)
  {
    error = moveInsteadOfCopy ? cuedeck::u8s(u8"Falha ao mover o ficheiro de média.")
                              : cuedeck::u8s(u8"Falha ao copiar o ficheiro de média.");
    return false;
  }

  // Garantir que o destino ficou dentro da pasta pedida (anti path-traversal).
  if (! dest.isAChildOf(destDir) && dest.getParentDirectory() != destDir)
  {
    dest.deleteFile();
    error = cuedeck::u8s(u8"Destino de média fora da pasta permitida.");
    return false;
  }

  // Preferir caminhos relativos à pasta de media do projecto (não ao SOURCE_DIR),
  // para MediaLibrary::resolvePath + projectRoot coincidirem.
  if (useProjectDir)
  {
    const auto mediaLibraryRoot = projectMediaDir.getFileName().equalsIgnoreCase("imported")
                                    ? projectMediaDir.getParentDirectory()
                                    : projectMediaDir;
    relativeOut = dest.getRelativePathFrom(mediaLibraryRoot).replaceCharacter('\\', '/');
  }
  else
  {
    const auto sourceRoot = juce::File(CUEDECK_SOURCE_DIR);
    if (dest.isAChildOf(sourceRoot))
      relativeOut = dest.getRelativePathFrom(sourceRoot).replaceCharacter('\\', '/');
    else
      relativeOut = "assets/demo/imported/" + dest.getFileName();
  }

  if (relativeOut.isEmpty())
    relativeOut = dest.getFileName();

  if (! isSafeRelativeMediaPath(relativeOut) && ! juce::File::isAbsolutePath(relativeOut))
  {
    dest.deleteFile();
    relativeOut.clear();
    error = cuedeck::u8s(u8"Caminho relativo de média rejeitado (path traversal).");
    return false;
  }

  if (absoluteOut != nullptr)
    *absoluteOut = dest;

  error.clear();
  return true;
}

juce::StringArray MediaImporter::collectAudioFilesInFolder(const juce::File& folder)
{
  juce::StringArray out;
  if (! folder.isDirectory())
    return out;

  for (const auto& entry : juce::RangedDirectoryIterator(folder, true, "*", juce::File::findFiles))
  {
    const auto file = entry.getFile();
    if (isSupportedExtension(file.getFileExtension()))
      out.add(file.getFullPathName());
  }
  out.sort(true);
  return out;
}
}

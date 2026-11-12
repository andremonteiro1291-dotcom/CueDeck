#include "media/MediaImporter.h"
#include "app/Utf8.h"

namespace cuedeck::media
{
juce::StringArray MediaImporter::supportedExtensions()
{
  return { "wav", "aiff", "aif", "flac", "mp3", "ogg" };
}

bool MediaImporter::isSupportedExtension(const juce::String& extension)
{
  const auto e = extension.trimCharactersAtStart(".").toLowerCase();
  return supportedExtensions().contains(e);
}

bool MediaImporter::importFile(const juce::File& source,
                               const juce::File& projectMediaDir,
                               juce::String& relativeOut,
                               juce::String& error)
{
  relativeOut.clear();

  if (! source.existsAsFile())
  {
    error = "Ficheiro de origem inexistente.";
    return false;
  }

  if (! isSupportedExtension(source.getFileExtension()))
  {
    error = cuedeck::u8s(u8"Extensão não suportada (wav/aiff/flac/mp3/ogg).");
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

  auto dest = destDir.getChildFile(source.getFileName());
  if (dest.existsAsFile())
    dest = destDir.getNonexistentSibling();

  if (! source.copyFileTo(dest))
  {
    error = cuedeck::u8s(u8"Falha ao copiar o ficheiro de média.");
    return false;
  }

  const auto sourceRoot = juce::File(CUEDECK_SOURCE_DIR);
  if (dest.isAChildOf(sourceRoot))
  {
    relativeOut = dest.getRelativePathFrom(sourceRoot).replaceCharacter('\\', '/');
  }
  else if (useProjectDir)
  {
    relativeOut = dest.getRelativePathFrom(projectMediaDir.getParentDirectory())
                    .replaceCharacter('\\', '/');
  }
  else
  {
    relativeOut = "assets/demo/imported/" + dest.getFileName();
  }

  if (relativeOut.isEmpty())
    relativeOut = dest.getFileName();

  error.clear();
  return true;
}
}

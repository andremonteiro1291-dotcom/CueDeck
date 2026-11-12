#include "media/MediaImporter.h"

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
    error = "Extensão não suportada (wav/aiff/flac/mp3/ogg).";
    return false;
  }

  const bool useProjectDir = projectMediaDir.getFullPathName().isNotEmpty();
  juce::File destDir = useProjectDir
                         ? projectMediaDir
                         : juce::File(CUEDECK_SOURCE_DIR).getChildFile("assets/demo/imported");

  if (! destDir.createDirectory() && ! destDir.isDirectory())
  {
    error = "Não foi possível criar a pasta de média.";
    return false;
  }

  auto dest = destDir.getChildFile(source.getFileName());
  if (dest.existsAsFile())
    dest = destDir.getNonexistentSibling();

  if (! source.copyFileTo(dest))
  {
    error = "Falha ao copiar o ficheiro de média.";
    return false;
  }

  if (useProjectDir)
  {
    // Relativo à pasta pai do media dir (raiz do projecto), com separadores '/'.
    relativeOut = dest.getRelativePathFrom(projectMediaDir.getParentDirectory())
                    .replaceCharacter('\\', '/');
    if (relativeOut.isEmpty())
      relativeOut = dest.getFileName();
  }
  else
  {
    relativeOut = "assets/demo/imported/" + dest.getFileName();
  }

  error.clear();
  return true;
}
}

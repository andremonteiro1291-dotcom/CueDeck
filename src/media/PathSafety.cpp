#include "media/PathSafety.h"

namespace cuedeck::media
{
bool isSafeFileName(const juce::String& fileName) noexcept
{
  if (fileName.isEmpty())
    return false;
  if (fileName.containsChar('/') || fileName.containsChar('\\') || fileName.contains(".."))
    return false;
  if (fileName == "." || fileName == "..")
    return false;
  return true;
}

juce::String sanitizeFileName(const juce::String& fileName)
{
  auto name = juce::File(fileName).getFileName();
  name = name.replaceCharacter('/', '_').replaceCharacter('\\', '_');
  while (name.contains(".."))
    name = name.replace("..", "_");
  if (name.isEmpty() || name == "." || name == "..")
    name = "media.bin";
  return name;
}

bool isSafeRelativeMediaPath(const juce::String& relativePath) noexcept
{
  if (relativePath.isEmpty())
    return false;
  if (juce::File::isAbsolutePath(relativePath))
    return false;
  if (relativePath.startsWithChar('/') || relativePath.startsWithChar('\\'))
    return false;
  // Pasta sem ficheiro (termina em separador) não é mediaPath válido.
  if (relativePath.endsWithChar('/') || relativePath.endsWithChar('\\'))
    return false;
  if (relativePath.contains(".."))
    return false;
  // Bloquear drive letters disfarçados em relative (C:foo).
  if (relativePath.length() >= 2 && relativePath[1] == ':')
    return false;
  return true;
}
}

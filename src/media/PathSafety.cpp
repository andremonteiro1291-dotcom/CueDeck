#include "media/PathSafety.h"

namespace cuedeck::media
{
bool isSafeFileName(const juce::String& fileName) noexcept
{
  if (fileName.isEmpty())
    return false;
  // Só whitespace ou espaços nas pontas não são nomes de ficheiro honestos.
  if (fileName.trim().isEmpty() || fileName != fileName.trim())
    return false;
  if (fileName.containsChar('/') || fileName.containsChar('\\') || fileName.contains(".."))
    return false;
  if (fileName == "." || fileName == "..")
    return false;
  return true;
}

juce::String sanitizeFileName(const juce::String& fileName)
{
  // Não usar juce::File() aqui: «.»/«..» resolvem para o cwd/pai no Windows
  // (ex.: nome da pasta de build) e mascaram o placeholder.
  auto name = fileName.trim();
  if (name.isEmpty() || name == "." || name == "..")
    return "media.bin";

  const int slash = juce::jmax(name.lastIndexOfChar('/'), name.lastIndexOfChar('\\'));
  if (slash >= 0)
    name = name.substring(slash + 1).trim();

  if (name.isEmpty() || name == "." || name == "..")
    return "media.bin";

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
  // Só whitespace / espaços nas pontas — rejeitar (não mascarar após trim noutro sítio).
  if (relativePath.trim().isEmpty() || relativePath != relativePath.trim())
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

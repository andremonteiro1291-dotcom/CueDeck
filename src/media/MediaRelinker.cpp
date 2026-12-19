#include "media/MediaRelinker.h"
#include "media/MediaLibrary.h"
#include "media/PathSafety.h"
#include "app/Utf8.h"

namespace cuedeck::media
{
RelinkResult relinkMissingAudioByFileName(cuedeck::persistence::Project& project,
                                          const std::vector<juce::File>& searchRoots)
{
  RelinkResult result;

  for (auto& cue : project.cues)
  {
    const auto type = cue.type.trim();
    if (! type.equalsIgnoreCase("Audio") && ! type.equalsIgnoreCase(cuedeck::u8s(u8"Áudio")))
      continue;
    if (cue.mediaPath.isEmpty())
      continue;

    ++result.attempted;
    const auto current = MediaLibrary::resolvePath(cue.mediaPath);
    if (current.existsAsFile())
      continue;

    const auto fileName = juce::File(cue.mediaPath).getFileName();
    if (! isSafeFileName(sanitizeFileName(fileName)))
    {
      ++result.stillMissing;
      result.notes.add(cue.number + cuedeck::u8s(u8": nome inseguro, não religado."));
      continue;
    }

    juce::File found;
    for (const auto& root : searchRoots)
    {
      if (! root.isDirectory())
        continue;
      const auto candidate = root.getChildFile(fileName);
      if (candidate.existsAsFile())
      {
        found = candidate;
        break;
      }
      // Procura um nível (imported/).
      for (const auto& child : root.findChildFiles(juce::File::findFiles, true, fileName))
      {
        found = child;
        break;
      }
      if (found.existsAsFile())
        break;
    }

    if (! found.existsAsFile())
    {
      ++result.stillMissing;
      result.notes.add(cue.number + ": " + fileName + cuedeck::u8s(u8" em falta."));
      continue;
    }

    const auto sourceRoot = juce::File(CUEDECK_SOURCE_DIR);
    juce::String relative;
    if (found.isAChildOf(sourceRoot))
      relative = found.getRelativePathFrom(sourceRoot).replaceCharacter('\\', '/');
    else
      relative = found.getFullPathName();

    if (! juce::File::isAbsolutePath(relative) && ! isSafeRelativeMediaPath(relative))
    {
      ++result.stillMissing;
      result.notes.add(cue.number + cuedeck::u8s(u8": caminho religado rejeitado."));
      continue;
    }

    cue.mediaPath = relative;
    ++result.relinked;
    result.notes.add(cue.number + cuedeck::u8s(u8": religado → ") + relative);
  }

  return result;
}
}

#include "media/MediaLibrary.h"
#include "media/PathSafety.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>

namespace cuedeck::media
{
namespace
{
bool isAudioExtension(const juce::String& ext)
{
  const auto e = ext.trimCharactersAtStart(".").toLowerCase();
  return e == "wav" || e == "aiff" || e == "aif"
      || e == "flac" || e == "mp3" || e == "ogg";
}

juce::AudioFormatManager& sharedFormats()
{
  static juce::AudioFormatManager fm;
  static bool ready = false;
  if (! ready)
  {
    fm.registerBasicFormats();
    ready = true;
  }
  return fm;
}

bool readMetadata(const juce::File& file, MediaEntry& out)
{
  std::unique_ptr<juce::AudioFormatReader> reader(sharedFormats().createReaderFor(file));
  if (reader == nullptr)
    return false;

  out.durationSec = reader->lengthInSamples > 0 && reader->sampleRate > 0.0
                      ? (double) reader->lengthInSamples / reader->sampleRate
                      : 0.0;
  out.channels = (int) reader->numChannels;
  out.sampleRate = reader->sampleRate;
  return true;
}

juce::String makeRelativeToRoot(const juce::File& file, const juce::File& root)
{
  auto rel = file.getRelativePathFrom(root);
  rel = rel.replaceCharacter('\\', '/');
  // Preferir caminho estável a partir de assets/ quando a raiz é assets/demo.
  const auto rootName = root.getFileName();
  if (rootName.equalsIgnoreCase("demo")
      && root.getParentDirectory().getFileName().equalsIgnoreCase("assets"))
    return "assets/demo/" + rel;
  return rel;
}
}

void MediaLibrary::scanDemoFolder(const juce::File& root)
{
  entries.clear();
  if (! root.isDirectory())
    return;

  for (const auto& entry : juce::RangedDirectoryIterator(root, true, "*", juce::File::findFiles))
  {
    const auto file = entry.getFile();
    if (! isAudioExtension(file.getFileExtension()))
      continue;

    MediaEntry media;
    media.relativePath = makeRelativeToRoot(file, root);
    media.displayName = file.getFileNameWithoutExtension();
    if (! readMetadata(file, media))
    {
      media.durationSec = 0.0;
      media.channels = 0;
      media.sampleRate = 0.0;
    }
    entries.push_back(std::move(media));
  }

  std::sort(entries.begin(), entries.end(),
            [](const MediaEntry& a, const MediaEntry& b)
            { return a.relativePath.compareIgnoreCase(b.relativePath) < 0; });
}

juce::File MediaLibrary::resolvePath(const juce::String& relativeOrAbsolute)
{
  if (relativeOrAbsolute.isEmpty())
    return {};

  if (juce::File::isAbsolutePath(relativeOrAbsolute))
    return juce::File(relativeOrAbsolute);

  if (! isSafeRelativeMediaPath(relativeOrAbsolute))
    return {};

  const auto root = juce::File(CUEDECK_SOURCE_DIR);
  const auto resolved = root.getChildFile(relativeOrAbsolute);
  if (! resolved.isAChildOf(root) && resolved != root)
    return {};
  return resolved;
}

bool MediaLibrary::probeReadable(const juce::File& file, double& durationSec, juce::String& error)
{
  durationSec = 0.0;
  if (! file.existsAsFile())
  {
    error = "Ficheiro em falta: " + file.getFullPathName();
    return false;
  }

  std::unique_ptr<juce::AudioFormatReader> reader(sharedFormats().createReaderFor(file));
  if (reader == nullptr)
  {
    error = "Sem decoder para " + file.getFileName()
            + ". Usa WAV, AIFF, FLAC, MP3 ou OGG.";
    return false;
  }

  if (reader->sampleRate > 0.0 && reader->lengthInSamples > 0)
    durationSec = (double) reader->lengthInSamples / reader->sampleRate;
  else
    durationSec = 0.0;

  error.clear();
  return true;
}
}

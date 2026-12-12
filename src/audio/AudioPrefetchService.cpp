#include "audio/AudioPrefetchService.h"
#include "app/Utf8.h"
#include "media/MediaLibrary.h"

namespace cuedeck::audio
{
juce::String AudioPrefetchService::stateLabel(PrefetchState s)
{
  switch (s)
  {
    case PrefetchState::Preparing: return cuedeck::u8s(u8"A preparar");
    case PrefetchState::Ready: return cuedeck::u8s(u8"Pronto");
    case PrefetchState::Unavailable: return cuedeck::u8s(u8"Indisponível");
  }
  return {};
}

void AudioPrefetchService::updateStandby(const std::vector<cuedeck::persistence::CueDefinition>& cues,
                                         int standbyIndex,
                                         const juce::File& /*mediaRoot*/)
{
  byId.clear();
  if (cues.empty() || standbyIndex < 0)
    return;

  int marked = 0;
  for (int i = standbyIndex; i < (int) cues.size() && marked < 2; ++i)
  {
    const auto& cue = cues[(size_t) i];
    if (! cue.enabled)
      continue;
    if (! cue.type.equalsIgnoreCase("Audio"))
      continue;

    PrefetchEntry entry;
    entry.cueId = cue.id;
    if (cue.mediaPath.isEmpty())
    {
      entry.state = PrefetchState::Unavailable;
      entry.detail = cuedeck::u8s(u8"sem media");
    }
    else
    {
      const auto file = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
      if (! file.existsAsFile())
      {
        entry.state = PrefetchState::Unavailable;
        entry.detail = cuedeck::u8s(u8"ficheiro em falta");
      }
      else
      {
        // Stub: marcar Ready se o ficheiro existe (sem descodificar no worker ainda).
        entry.state = PrefetchState::Ready;
        entry.detail = {};
      }
    }
    byId[cue.id.toStdString()] = entry;
    ++marked;
  }
}

PrefetchEntry AudioPrefetchService::statusFor(const juce::String& cueId) const
{
  const auto it = byId.find(cueId.toStdString());
  if (it == byId.end())
    return {};
  return it->second;
}

juce::String AudioPrefetchService::statusStringFor(const juce::String& cueId) const
{
  const auto e = statusFor(cueId);
  if (e.cueId.isEmpty())
    return {};
  auto s = stateLabel(e.state);
  if (e.detail.isNotEmpty())
    s << " (" << e.detail << ")";
  return s;
}
}

#include "audio/AudioPrefetchService.h"
#include "app/Utf8.h"
#include "media/MediaLibrary.h"

#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace cuedeck::audio
{
namespace
{
constexpr int kWarmSamples = 8192;

#if JUCE_WINDOWS
/** SEH sem objectos C++ locais (regra MSVC C2712). */
int sehReaderRead(juce::AudioFormatReader* reader,
                  float* const* destChannels,
                  int numDestChannels,
                  int numSamples) noexcept
{
  if (reader == nullptr || destChannels == nullptr || numDestChannels <= 0 || numSamples <= 0)
    return 0;
  __try
  {
    return reader->read(destChannels, numDestChannels, 0, numSamples) ? 1 : 0;
  }
  __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
              ? EXCEPTION_EXECUTE_HANDLER
              : EXCEPTION_CONTINUE_SEARCH)
  {
    return -1;
  }
}

juce::AudioFormatReader* sehCreateReader(juce::AudioFormatManager& formats,
                                         const juce::File& file) noexcept
{
  __try
  {
    return formats.createReaderFor(file);
  }
  __except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION
              ? EXCEPTION_EXECUTE_HANDLER
              : EXCEPTION_CONTINUE_SEARCH)
  {
    return nullptr;
  }
}
#endif

void applyWarmDecode(const juce::File& file, PrefetchEntry& result)
{
  // Format manager local ao job — evita estado partilhado entre threads.
  juce::AudioFormatManager localFormats;
  localFormats.registerBasicFormats();

#if JUCE_WINDOWS
  std::unique_ptr<juce::AudioFormatReader> reader(sehCreateReader(localFormats, file));
#else
  std::unique_ptr<juce::AudioFormatReader> reader(localFormats.createReaderFor(file));
#endif

  if (reader == nullptr || reader->lengthInSamples <= 0 || reader->sampleRate <= 0.0
      || reader->numChannels <= 0)
  {
    result.state = PrefetchState::Unavailable;
    result.detail = cuedeck::u8s(u8"formato inválido");
    return;
  }

  const int channels = juce::jmax(1, juce::jmin(2, (int) reader->numChannels));
  const int n = (int) juce::jmin((juce::int64) kWarmSamples, reader->lengthInSamples);
  if (n <= 0)
  {
    result.state = PrefetchState::Unavailable;
    result.detail = cuedeck::u8s(u8"formato inválido");
    return;
  }

  juce::AudioBuffer<float> warm(channels, n);
  warm.clear();

#if JUCE_WINDOWS
  const int readOk = sehReaderRead(reader.get(), warm.getArrayOfWritePointers(), channels, n);
  if (readOk < 0)
  {
    result.state = PrefetchState::Unavailable;
    result.detail = cuedeck::u8s(u8"decode falhou (protecção)");
    return;
  }
  if (readOk == 0)
  {
    result.state = PrefetchState::Unavailable;
    result.detail = cuedeck::u8s(u8"erro de decode");
    return;
  }
#else
  if (! reader->read(warm.getArrayOfWritePointers(), channels, 0, n))
  {
    result.state = PrefetchState::Unavailable;
    result.detail = cuedeck::u8s(u8"erro de decode");
    return;
  }
#endif

  result.state = PrefetchState::Ready;
  result.readAheadSamples = kWarmSamples;
}
}

AudioPrefetchService::AudioPrefetchService()
  : juce::Thread("CuePrefetch")
{
  formats.registerBasicFormats();
}

AudioPrefetchService::~AudioPrefetchService()
{
  requestStopWorker();
}

void AudioPrefetchService::requestStopWorker()
{
  generation.fetch_add(1);
  signalThreadShouldExit();
  notify();
  stopThread(4000);
}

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
  juce::String scheduleKey;
  std::vector<Job> candidateJobs;
  std::unordered_map<std::string, PrefetchEntry> nextMap;

  if (! cues.empty() && standbyIndex >= 0)
  {
    int marked = 0;
    for (int i = standbyIndex; i < (int) cues.size() && marked < 2; ++i)
    {
      const auto& cue = cues[(size_t) i];
      if (! cue.enabled || ! cue.type.equalsIgnoreCase("Audio"))
        continue;

      PrefetchEntry entry;
      entry.cueId = cue.id;
      scheduleKey += cue.id + "|" + cue.mediaPath + ";";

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
          // Se já Ready para este cueId+path, manter — não recomeçar decode.
          PrefetchEntry previous;
          {
            const juce::ScopedLock sl(lock);
            const auto it = byId.find(cue.id.toStdString());
            if (it != byId.end())
              previous = it->second;
          }
          if (previous.state == PrefetchState::Ready && previous.cueId == cue.id)
          {
            entry = previous;
          }
          else
          {
            entry.state = PrefetchState::Preparing;
            Job job;
            job.cueId = cue.id;
            job.file = file;
            candidateJobs.push_back(std::move(job));
          }
        }
      }
      nextMap[cue.id.toStdString()] = entry;
      ++marked;
    }
  }

  {
    const juce::ScopedLock sl(lock);
    if (scheduleKey == lastScheduleKey && candidateJobs.empty())
    {
      // Mesmo alvo; só refrescar mapa se Ready/Unavailable já conhecido.
      for (auto& kv : nextMap)
      {
        const auto it = byId.find(kv.first);
        if (it != byId.end())
          kv.second = it->second;
      }
      byId.swap(nextMap);
      return;
    }
    lastScheduleKey = scheduleKey;

    const int gen = generation.fetch_add(1) + 1;
    for (auto& job : candidateJobs)
      job.generation = gen;

    // Preservar Ready já obtido para ids que permanecem.
    for (auto& kv : nextMap)
    {
      if (kv.second.state == PrefetchState::Ready)
        continue;
      const auto it = byId.find(kv.first);
      if (it != byId.end() && it->second.state == PrefetchState::Ready
          && it->second.cueId == kv.second.cueId)
        kv.second = it->second;
    }

    byId.swap(nextMap);
    queue = std::move(candidateJobs);
  }

  if (! isThreadRunning())
    startThread(juce::Thread::Priority::background);
  notify();
}

void AudioPrefetchService::run()
{
  while (! threadShouldExit())
  {
    Job job;
    bool have = false;
    {
      const juce::ScopedLock sl(lock);
      if (! queue.empty())
      {
        job = queue.front();
        queue.erase(queue.begin());
        have = true;
      }
    }
    if (! have)
    {
      wait(200);
      continue;
    }
    if (job.generation != generation.load() || threadShouldExit())
      continue;

    PrefetchEntry result;
    result.cueId = job.cueId;
    applyWarmDecode(job.file, result);

    if (job.generation != generation.load() || threadShouldExit())
      continue;
    {
      const juce::ScopedLock sl(lock);
      byId[job.cueId.toStdString()] = result;
    }
  }
}

PrefetchEntry AudioPrefetchService::statusFor(const juce::String& cueId) const
{
  const juce::ScopedLock sl(lock);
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

int AudioPrefetchService::warmReadAheadSamples(const juce::String& cueId) const
{
  const auto e = statusFor(cueId);
  if (e.state == PrefetchState::Ready)
    return juce::jmax(0, e.readAheadSamples);
  return 0;
}
}

#include "audio/AudioPrefetchService.h"
#include "app/Utf8.h"
#include "media/MediaLibrary.h"

#include <cmath>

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
                  juce::int64 startSample,
                  int numSamples) noexcept
{
  if (reader == nullptr || destChannels == nullptr || numDestChannels <= 0 || numSamples <= 0)
    return 0;
  __try
  {
    return reader->read(destChannels, numDestChannels, startSample, numSamples) ? 1 : 0;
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

void applyWarmDecode(const juce::File& file, double startSec, PrefetchEntry& result)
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
  const double safeStart = std::isfinite(startSec) ? juce::jmax(0.0, startSec) : 0.0;
  juce::int64 startSample = (juce::int64) std::llround(safeStart * reader->sampleRate);
  if (startSample >= reader->lengthInSamples)
    startSample = juce::jmax((juce::int64) 0, reader->lengthInSamples - 1);

  const int n = (int) juce::jmin((juce::int64) kWarmSamples,
                                 reader->lengthInSamples - startSample);
  if (n <= 0)
  {
    result.state = PrefetchState::Unavailable;
    result.detail = cuedeck::u8s(u8"formato inválido");
    return;
  }

  juce::AudioBuffer<float> warm(channels, n);
  warm.clear();

#if JUCE_WINDOWS
  const int readOk = sehReaderRead(reader.get(), warm.getArrayOfWritePointers(), channels,
                                   startSample, n);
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
  if (! reader->read(warm.getArrayOfWritePointers(), channels, startSample, n))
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
      entry.mediaPath = cue.mediaPath;
      // Incluir IN na chave: mudança de região invalida o warm no início antigo.
      scheduleKey += cue.id + "|" + cue.mediaPath + "|"
                     + juce::String(cue.startSec, 3) + ";";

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
          PrefetchEntry previous;
          {
            const juce::ScopedLock sl(lock);
            const auto it = byId.find(cue.id.toStdString());
            if (it != byId.end())
              previous = it->second;
          }
          const bool sameSource = previous.state == PrefetchState::Ready
                               && previous.cueId == cue.id
                               && previous.mediaPath == cue.mediaPath;
          if (sameSource)
          {
            entry = previous;
            entry.mediaPath = cue.mediaPath;
          }
          else
          {
            entry.state = PrefetchState::Preparing;
            Job job;
            job.cueId = cue.id;
            job.mediaPath = cue.mediaPath;
            job.file = file;
            job.startSec = cue.startSec;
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
    // Mesmo alvo: NÃO re-enfileirar nem incrementar generation.
    // Antes, cada tick do timer (~15 Hz) cancelava o job em curso e a standby
    // ficava presa em «A preparar» / «Pronto» a oscilar — o GO não depende
    // disto, mas o rótulo confundia o operador.
    if (scheduleKey == lastScheduleKey)
    {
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

    for (auto& kv : nextMap)
    {
      if (kv.second.state == PrefetchState::Ready)
        continue;
      const auto it = byId.find(kv.first);
      if (it != byId.end() && it->second.state == PrefetchState::Ready
          && it->second.cueId == kv.second.cueId
          && it->second.mediaPath == kv.second.mediaPath)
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
    result.mediaPath = job.mediaPath;
    applyWarmDecode(job.file, job.startSec, result);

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
  // Ready = silêncio na UI («Preparada · GO»). Só mostrar quando ainda
  // prepara ou quando o ficheiro falha — o GO não espera pelo prefetch.
  if (e.state == PrefetchState::Ready)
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

#include "audio/MasterRecorder.h"
#include "app/Utf8.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace cuedeck::audio
{
namespace
{
constexpr int kFifoFrames = 65536;
constexpr std::int64_t kWavByteBudget = 0xF0000000LL;

bool isLtcId(const juce::String& busId)
{
  return busId.equalsIgnoreCase("ltc") || busId.equalsIgnoreCase("bus.ltc");
}

bool isLtcRole(const juce::String* role)
{
  return role != nullptr && role->equalsIgnoreCase("LTC");
}
}

struct MasterRecorder::Impl
{
  Impl()
    : fifo(kFifoFrames)
  {
    fifoData.assign((size_t) kFifoFrames * 2, 0.0f);
    left.resize(4096);
    right.resize(4096);
  }

  void setStatus(const juce::String& text)
  {
    const juce::ScopedLock sl(statusLock);
    statusText = text;
  }

  juce::String copyStatus() const
  {
    const juce::ScopedLock sl(statusLock);
    return statusText;
  }

  bool writeFrames(const float* interleaved, int frames)
  {
    if (writer == nullptr || frames <= 0)
      return false;

    const int bytesPerFrame = juce::jmax(1, (bitDepth / 8) * 2);
    const auto nextBytes = bytesWritten + (std::int64_t) frames * bytesPerFrame;
    if (nextBytes >= kWavByteBudget)
    {
      hitSizeLimit.store(true, std::memory_order_relaxed);
      return false;
    }

    const int n = juce::jmin(frames, (int) left.size());
    for (int i = 0; i < n; ++i)
    {
      left[(size_t) i] = interleaved[(size_t) i * 2];
      right[(size_t) i] = interleaved[(size_t) i * 2 + 1];
    }
    const float* channels[] = { left.data(), right.data() };
    if (! writer->writeFromFloatArrays(channels, 2, n))
      return false;
    bytesWritten = nextBytes;
    return n == frames;
  }

  void discardReady()
  {
    const int ready = fifo.getNumReady();
    if (ready <= 0)
      return;
    dropped.fetch_add(ready, std::memory_order_relaxed);
    const auto scope = fifo.read(ready);
    juce::ignoreUnused(scope);
  }

  void drainToDisk()
  {
    std::vector<float> block((size_t) 4096 * 2, 0.0f);
    while (fifo.getNumReady() > 0 && ! diskFailed.load(std::memory_order_relaxed)
           && ! hitSizeLimit.load(std::memory_order_relaxed))
    {
      const int chunk = juce::jmin(fifo.getNumReady(), 4096);
      const auto scope = fifo.read(chunk);
      auto take = [&](int index, int count, int destFrame)
      {
        if (count <= 0)
          return;
        std::memcpy(block.data() + (size_t) destFrame * 2,
                    fifoData.data() + (size_t) index * 2,
                    sizeof(float) * (size_t) count * 2);
      };
      take(scope.startIndex1, scope.blockSize1, 0);
      take(scope.startIndex2, scope.blockSize2, scope.blockSize1);
      if (! writeFrames(block.data(), chunk))
      {
        if (! hitSizeLimit.load(std::memory_order_relaxed))
          diskFailed.store(true, std::memory_order_relaxed);
        break;
      }
    }
  }

  void closeWriter()
  {
    writer.reset();
  }

  class WriterThread final : public juce::Thread
  {
  public:
    explicit WriterThread(Impl& implIn)
      : juce::Thread("CueDeckMasterRecorder"),
        impl(implIn)
    {
    }

    void run() override
    {
      while (! threadShouldExit())
      {
        if (impl.diskFailed.load(std::memory_order_relaxed)
            || impl.hitSizeLimit.load(std::memory_order_relaxed))
          break;

        if (impl.fifo.getNumReady() == 0)
        {
          if (! impl.recording.load(std::memory_order_acquire))
          {
            wait(20);
            if (impl.fifo.getNumReady() == 0)
              break;
          }
          else
          {
            wait(10);
          }
          continue;
        }

        impl.drainToDisk();
      }

      if (! impl.cancelFile.load(std::memory_order_acquire))
        impl.drainToDisk();

      if (impl.hitSizeLimit.load(std::memory_order_relaxed))
      {
        impl.discardReady();
        impl.setStatus(cuedeck::u8s(u8"Gravação parada antes de 4 GB para o WAV continuar válido. A reprodução segue."));
      }
      else if (impl.diskFailed.load(std::memory_order_relaxed))
      {
        impl.discardReady();
        impl.setStatus(cuedeck::u8s(u8"Disco cheio ou lento. A gravação parou e a reprodução continua."));
      }

      impl.closeWriter();
      impl.recording.store(false, std::memory_order_release);

      if (impl.cancelFile.load(std::memory_order_acquire))
      {
        impl.file.deleteFile();
        impl.setStatus(cuedeck::u8s(u8"Gravação cancelada."));
      }
      else if (! impl.diskFailed.load(std::memory_order_relaxed)
               && ! impl.hitSizeLimit.load(std::memory_order_relaxed))
      {
        impl.setStatus(cuedeck::u8s(u8"Toma fechada: ") + impl.file.getFullPathName());
      }
    }

    Impl& impl;
  };

  juce::AbstractFifo fifo;
  std::vector<float> fifoData;
  std::vector<float> left;
  std::vector<float> right;
  std::vector<juce::String> busIds;
  std::unique_ptr<juce::AudioFormatWriter> writer;
  std::unique_ptr<juce::Thread> thread;
  juce::File file;
  int sampleRate = 48000;
  int bitDepth = 24;
  std::int64_t bytesWritten = 0;
  std::atomic<bool> recording { false };
  std::atomic<bool> cancelFile { false };
  std::atomic<bool> diskFailed { false };
  std::atomic<bool> hitSizeLimit { false };
  std::atomic<std::int64_t> dropped { 0 };
  mutable juce::CriticalSection statusLock;
  juce::String statusText { cuedeck::u8s(u8"Gravação parada.") };
};

MasterRecorder::MasterRecorder()
  : impl(std::make_unique<Impl>())
{
}

MasterRecorder::~MasterRecorder()
{
  stop();
}

bool MasterRecorder::start(const juce::File& directory,
                           const juce::StringArray& busIds,
                           int sampleRate,
                           int bitDepth,
                           juce::String& error)
{
  if (impl->recording.load(std::memory_order_acquire) || (impl->thread != nullptr && impl->thread->isThreadRunning()))
  {
    error = cuedeck::u8s(u8"Já está a gravar.");
    return false;
  }

  if (sampleRate <= 0)
  {
    error = cuedeck::u8s(u8"Sample rate inválida para a gravação.");
    return false;
  }

  const int depth = bitDepth == 0 ? 24 : bitDepth;
  if (depth != 24 && depth != 32)
  {
    error = cuedeck::u8s(u8"A gravação aceita 24 bit ou 32 bit float.");
    return false;
  }

  if (directory.existsAsFile() || ! directory.createDirectory())
  {
    error = cuedeck::u8s(u8"Não foi possível criar a pasta de gravação.");
    return false;
  }

  if (directory.getBytesFreeOnVolume() <= 0)
  {
    error = cuedeck::u8s(u8"Não há espaço livre no disco.");
    return false;
  }

  std::vector<juce::String> chosen;
  if (busIds.isEmpty())
  {
    chosen.push_back("bus.pa");
  }
  else
  {
    for (const auto& id : busIds)
    {
      if (id.isEmpty() || isLtcId(id))
        continue;
      if (std::find(chosen.begin(), chosen.end(), id) == chosen.end())
        chosen.push_back(id);
    }
  }

  if (chosen.empty())
  {
    error = cuedeck::u8s(u8"Não há masters para gravar. O LTC não entra na toma.");
    return false;
  }

  const auto stamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");
  const auto file = directory.getNonexistentChildFile("CueDeck_master_" + stamp, ".wav", false);
  std::unique_ptr<juce::FileOutputStream> stream(file.createOutputStream());
  if (stream == nullptr || ! stream->openedOk())
  {
    error = cuedeck::u8s(u8"Não foi possível criar o ficheiro de gravação.");
    file.deleteFile();
    return false;
  }

  juce::WavAudioFormat wav;
  std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(),
                                                                      sampleRate,
                                                                      2,
                                                                      depth,
                                                                      {},
                                                                      0));
  if (writer == nullptr)
  {
    error = cuedeck::u8s(u8"Não foi possível abrir o escritor WAV.");
    stream.reset();
    file.deleteFile();
    return false;
  }
  stream.release();

  impl->closeWriter();
  impl->writer = std::move(writer);
  impl->file = file;
  impl->sampleRate = sampleRate;
  impl->bitDepth = depth;
  impl->bytesWritten = 0;
  impl->hitSizeLimit.store(false, std::memory_order_relaxed);
  impl->diskFailed.store(false, std::memory_order_relaxed);
  impl->cancelFile.store(false, std::memory_order_relaxed);
  impl->dropped.store(0, std::memory_order_relaxed);
  impl->busIds = std::move(chosen);
  {
    const juce::ScopedLock sl(impl->statusLock);
    // O FIFO só é reiniciado com a gravação ainda desligada.
  }
  impl->fifo.reset();
  impl->setStatus(cuedeck::u8s(u8"A gravar ") + file.getFileName()
                  + cuedeck::u8s(u8". LTC, click e preview ficam de fora salvo pedido explícito de click ou preview."));
  impl->thread = std::make_unique<Impl::WriterThread>(*impl);
  impl->recording.store(true, std::memory_order_release);
  impl->thread->startThread();
  return true;
}

void MasterRecorder::stop()
{
  if (impl->thread == nullptr)
  {
    impl->recording.store(false, std::memory_order_release);
    return;
  }

  impl->cancelFile.store(false, std::memory_order_release);
  impl->recording.store(false, std::memory_order_release);
  impl->thread->notify();
  impl->thread->stopThread(5000);
  impl->thread.reset();
  impl->busIds.clear();
}

void MasterRecorder::cancel()
{
  if (impl->thread == nullptr && ! impl->recording.load(std::memory_order_acquire))
    return;

  impl->cancelFile.store(true, std::memory_order_release);
  impl->recording.store(false, std::memory_order_release);
  if (impl->thread != nullptr)
  {
    impl->thread->notify();
    impl->thread->stopThread(5000);
    impl->thread.reset();
  }
  else if (impl->file.existsAsFile())
  {
    impl->closeWriter();
    impl->file.deleteFile();
    impl->setStatus(cuedeck::u8s(u8"Gravação cancelada."));
  }
  impl->busIds.clear();
}

bool MasterRecorder::isRecording() const noexcept
{
  return impl->recording.load(std::memory_order_acquire);
}

juce::String MasterRecorder::status() const
{
  return impl->copyStatus();
}

std::int64_t MasterRecorder::droppedFrames() const noexcept
{
  return impl->dropped.load(std::memory_order_relaxed);
}

bool MasterRecorder::shouldRecordBus(const juce::String& busId, const juce::String* role) const noexcept
{
  if (! impl->recording.load(std::memory_order_acquire))
    return false;
  if (isLtcId(busId) || isLtcRole(role))
    return false;

  for (const auto& id : impl->busIds)
    if (id == busId)
      return true;
  return false;
}

void MasterRecorder::pushStereo(const float* interleaved, int numFrames) noexcept
{
  if (! impl->recording.load(std::memory_order_acquire) || interleaved == nullptr || numFrames <= 0)
    return;
  if (impl->diskFailed.load(std::memory_order_relaxed) || impl->hitSizeLimit.load(std::memory_order_relaxed))
    return;

  int written = 0;
  while (written < numFrames)
  {
    const int freeFrames = impl->fifo.getFreeSpace();
    if (freeFrames <= 0)
    {
      impl->dropped.fetch_add(numFrames - written, std::memory_order_relaxed);
      break;
    }

    const int chunk = juce::jmin(numFrames - written, freeFrames);
    const auto scope = impl->fifo.write(chunk);
    if (scope.blockSize1 > 0)
      std::memcpy(impl->fifoData.data() + (size_t) scope.startIndex1 * 2,
                  interleaved + (size_t) written * 2,
                  sizeof(float) * (size_t) scope.blockSize1 * 2);
    if (scope.blockSize2 > 0)
      std::memcpy(impl->fifoData.data() + (size_t) scope.startIndex2 * 2,
                  interleaved + (size_t) (written + scope.blockSize1) * 2,
                  sizeof(float) * (size_t) scope.blockSize2 * 2);
    written += chunk;
  }
}
}

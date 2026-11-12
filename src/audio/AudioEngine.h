#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_events/juce_events.h>

#include "audio/AsrcLinearResampler.h"
#include "audio/AsrcOccupancyController.h"
#include "audio/MasterRecorder.h"
#include "persistence/ProjectStore.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <vector>

namespace cuedeck::audio
{
// Pool fixo, criado com o motor, antes do callback. O valor de omissão é 16.
// Subir este número (a pesquisa aponta 128) exige um perfil medido do tempo
// máximo do callback, no PC e no driver nomeados. Sem esse perfil, 128 vozes
// não estão demonstradas. -DCUEDECK_MAX_VOICES altera o tecto na compilação;
// o valor de omissão permanece 16.
#ifndef CUEDECK_MAX_VOICES
 #define CUEDECK_MAX_VOICES 16
#endif

struct VoiceSnapshot
{
  juce::String cueId;
  juce::String outputLabel;
  bool loop = false;
  juce::String label;
  juce::String busId;
  double progress = 0.0; // 0..1
  double positionSec = 0.0;
  double lengthSec = 0.0;
  bool playing = false;
};

/** Wait activa no motor (amostras → segundos na message thread). */
struct WaitSnapshot
{
  juce::String cueId;
  double remainingSec = 0.0;
};

struct BusMeter
{
  juce::String busId;
  float peakL = 0.0f;
  float peakR = 0.0f;
};

/** Região de reprodução de uma cue. Valores por omissão tocam o ficheiro inteiro, sem fade.
    endSec == 0 toca até ao fim do ficheiro. fadeOutSec só desce até ao silêncio no fim
    quando não há loop e endSec > startSec. */
struct PlayRegion
{
  double startSec = 0.0;
  double endSec = 0.0;
  double fadeInSec = 0.0;
  double fadeOutSec = 0.0;
  bool loop = false;
};

class AudioEngine final : private juce::AudioIODeviceCallback,
                          private juce::AsyncUpdater
{
public:
  // Tecto de polifonia. Não cresce no callback e não rouba uma voz em curso.
  static constexpr int kMaxVoices = CUEDECK_MAX_VOICES;
  static_assert(kMaxVoices >= 1 && kMaxVoices <= 128,
                "CUEDECK_MAX_VOICES tem de ficar entre 1 e 128");

  AudioEngine();
  ~AudioEngine() override;

  void prepare(int sampleRate, int blockSize);
  void shutdown();
  void setBuses(const std::vector<cuedeck::persistence::BusDefinition>& buses);
  void setRouting(const std::vector<cuedeck::persistence::RoutingEntry>& routing);
  bool playFileToOutputs(const juce::File& file,
                         const std::vector<cuedeck::persistence::BusSend>& sends,
                         const juce::String& label, double gainDb,
                         const juce::String& cueId, const PlayRegion& region,
                         juce::String& error);
  void stopCue(const juce::String& cueId);
  void pauseResumeCue(const juce::String& cueId);
  void setCueLoop(const juce::String& cueId, bool enabled);
  void setBusGainDb(const juce::String& busId, double gainDb);
  /** Rampa linear no domínio linear até targetDb em fadeSec (0 = instantâneo). */
  void fadeBusGainDb(const juce::String& busId, double targetDb, double fadeSec);
  void setBusMuted(const juce::String& busId, bool muted);
  void setBusSolo(const juce::String& busId, bool solo);
  double getBusGainDb(const juce::String& busId) const;
  bool isBusMuted(const juce::String& busId) const;
  bool isBusSolo(const juce::String& busId) const;

  bool playFile(const juce::File& file,
                const juce::String& busId,
                const juce::String& label,
                juce::String& error);
  bool playFile(const juce::File& file,
                const juce::String& busId,
                const juce::String& label,
                double gainDb,
                juce::String& error);
  bool playFile(const juce::File& file,
                const juce::String& busId,
                const juce::String& label,
                double gainDb,
                const juce::String& cueId,
                juce::String& error);
  bool playFile(const juce::File& file,
                const juce::String& busId,
                const juce::String& label,
                double gainDb,
                const juce::String& cueId,
                const PlayRegion& region,
                juce::String& error);

  /** Altera o ganho de uma cue que já está a tocar, sem a reiniciar. */
  void setLiveCueGainDb(const juce::String& cueId, double gainDb);

  /** Chamado na thread de mensagens quando uma voz chega ao fim da região sozinha.
      Stop e Panic não disparam. O handler não corre com o lock do callback. */
  void setNaturalEndHandler(std::function<void(const juce::String& cueId)> handler);

  /** Conta a duração de uma Wait na audio thread. durationSec <= 0 dispara já o fim natural.
      Stop e Panic cancelam sem disparar. */
  void armWait(const juce::String& cueId, double durationSec);
  void cancelAllWaits();
  bool applyDeviceSetup(int sampleRate,
                        int bufferSize,
                        const juce::String& preferredDeviceName,
                        juce::String& error);

  /** Abre um segundo dispositivo. Não troca para as colunas de omissão se o nome falhar. */
  bool openSecondaryOutput(const juce::String& deviceName,
                           int sampleRate,
                           int bufferSize,
                           juce::String& error);
  void closeSecondaryOutput();
  juce::String secondaryStatus() const;
  bool hasSecondaryOpen() const noexcept { return secondaryOpen.load(); }
  /** Frames descartados no push PA→FIFO (overflow). Sem ASRC adaptativo ainda. */
  std::uint64_t secondaryOverflowFrames() const noexcept
  {
    return secondaryOverflowFramesCount.load(std::memory_order_relaxed);
  }
  /** Blocos do dispositivo secundário sem amostras suficientes (underflow). */
  std::uint64_t secondaryUnderflowBlocks() const noexcept
  {
    return secondaryUnderflowBlocksCount.load(std::memory_order_relaxed);
  }

  bool startMasterRecording(const juce::File& directory,
                            const juce::StringArray& busIds,
                            int bitDepth,
                            juce::String& error);
  void stopMasterRecording();
  void cancelMasterRecording();
  bool isMasterRecording() const noexcept;
  juce::String masterRecordingStatus() const;
  std::int64_t masterRecordingDroppedFrames() const noexcept;

  void stopAllWithFade(int fadeMs);
  void stopAllImmediate();
  void pauseAll();
  void resumeAll();
  void panic();
  void clearPanic();

  int activeVoiceCount() const;
  int maxVoices() const noexcept { return kMaxVoices; }
  juce::String deviceStatus() const;
  /** Falso se o callback do PA parou ou a abertura falhou. Sem auto-fallback. */
  bool isPrimaryDeviceOpen() const noexcept { return primaryDeviceOpen.load(); }
  bool isPanicked() const noexcept { return panicked.load(); }
  int sampleRate() const noexcept { return currentSampleRate; }
  int bufferSize() const noexcept { return currentBlockSize; }

  std::vector<VoiceSnapshot> getVoiceSnapshots() const;
  /** Contagens decrescentes das Wait activas (não dispara AutoFollow). */
  std::vector<WaitSnapshot> getActiveWaits() const;
  std::vector<BusMeter> getBusMeters() const;
  juce::StringArray getAvailableDeviceNames();

  juce::AudioDeviceManager& getDeviceManager() noexcept { return deviceManager; }

private:
  friend struct AudioEngineTestAccess;
  struct Voice
  {
    std::unique_ptr<juce::AudioFormatReaderSource> source;
    juce::AudioTransportSource transport;
    juce::String busId;
    std::vector<cuedeck::persistence::BusSend> sends;
    juce::String label;
    juce::String cueId;
    double lengthSec = 0.0;
    double regionStartSec = 0.0;
    double regionEndSec = 0.0;
    double fadeInSec = 0.0;
    double fadeOutSec = 0.0;
    double blockOriginSec = 0.0;
    int renderedInBlock = 0;
    int loopRestartSample = -1;
    bool loopedOnce = false;
    bool inUse = false;
    bool paused = false;
    bool loopRegion = false;
    float voiceGain = 1.0f;
    std::atomic<float> targetVoiceGain { 1.0f };
    float fadeGain = 1.0f;
    float fadeStep = 0.0f;
    float fadeInGain = 1.0f;
    bool stopping = false;
  };

  void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                        int numInputChannels,
                                        float* const* outputChannelData,
                                        int numOutputChannels,
                                        int numSamples,
                                        const juce::AudioIODeviceCallbackContext& context) override;
  void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
  void audioDeviceStopped() override;
  void handleAsyncUpdate() override;

  void queueNaturalEnd(const juce::String& cueId);
  void tickWaits(int numSamples);

  struct WaitArm
  {
    juce::String cueId;
    std::int64_t samplesRemaining = 0;
  };

  int findFreeVoice() const;
  float busGainLinear(const juce::String& busId) const;
  bool busAudible(const juce::String& busId) const;
  void tickBusFades(int numSamples);
  void freeVoice(Voice& v);
  void decayMeters(int numSamples);

  struct BusFadeState
  {
    juce::String busId;
    float currentLin = 1.0f;
    float targetLin = 1.0f;
    float stepPerSample = 0.0f;
  };
  bool pullRegionAudio(Voice& v, juce::AudioBuffer<float>& dest, int numSamples);
  bool rewindToRegionStart(Voice& v);
  float regionEnvelope(const Voice& voice, double filePos) const noexcept;
  bool isClickBus(const juce::String& busId) const;
  void pushSecondaryFrames(const float* interleaved, int numFrames) noexcept;
  void renderSecondaryOutput(float* const* outputChannelData, int numOutputChannels, int numSamples) noexcept;
  void setSecondaryStatus(const juce::String& text);

  class SecondaryOutputCallback final : public juce::AudioIODeviceCallback
  {
  public:
    explicit SecondaryOutputCallback(AudioEngine& engineIn) noexcept : engine(engineIn) {}

    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                          int numInputChannels,
                                          float* const* outputChannelData,
                                          int numOutputChannels,
                                          int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice*) override {}
    /** O dispositivo secundário parou. Só fecha o feed e o estado; não toca nas vozes do PA. */
    void audioDeviceStopped() override;

  private:
    AudioEngine& engine;
  };

  static constexpr int kSecondaryFifoFrames = 8192;

  SecondaryOutputCallback secondaryCallback;
  juce::AudioDeviceManager secondaryDeviceManager;
  juce::AbstractFifo secondaryFifo { kSecondaryFifoFrames };
  std::vector<float> secondaryFifoData;
  std::vector<float> clickToSecondary;
  std::vector<float> masterToRecord;
  AsrcOccupancyController secondaryAsrc;
  std::vector<float> secondaryAsrcIn;
  std::vector<float> secondaryAsrcOut;
  MasterRecorder masterRecorder;
  std::atomic<bool> secondaryOpen { false };
  std::atomic<bool> secondaryFeed { false };
  std::atomic<std::uint64_t> secondaryOverflowFramesCount { 0 };
  std::atomic<std::uint64_t> secondaryUnderflowBlocksCount { 0 };
  mutable juce::CriticalSection secondaryStatusLock;
  juce::String secondaryStatusText;

  juce::AudioDeviceManager deviceManager;
  juce::AudioFormatManager formatManager;
  std::array<Voice, kMaxVoices> voices {};
  std::vector<cuedeck::persistence::BusDefinition> buses;
  std::vector<cuedeck::persistence::RoutingEntry> outputRouting;
  std::vector<BusFadeState> busFades;
  mutable juce::CriticalSection lock;
  std::function<void(const juce::String& cueId)> naturalEndHandler;
  std::vector<juce::String> pendingNaturalEnds;
  std::vector<WaitArm> activeWaits;
  std::atomic<bool> panicked { false };
  std::atomic<bool> primaryDeviceOpen { false };
  int currentSampleRate = 48000;
  int currentBlockSize = 256;
  juce::String status { "inicializando" };

  // Lugares de medidor para mais buses. O perfil de 32 masters ainda não foi medido.
  static constexpr int kMeterSlots = 32;
  std::array<std::atomic<float>, kMeterSlots> meterPeakL {};
  std::array<std::atomic<float>, kMeterSlots> meterPeakR {};
};
}

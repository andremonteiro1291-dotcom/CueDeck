#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_events/juce_events.h>

#include "audio/AsrcLinearResampler.h"
#include "audio/AsrcOccupancyController.h"
#include "audio/DeviceSlotEndpoint.h"
#include "audio/MasterRecorder.h"
#include "audio/PluginChain.h"
#include "audio/LiveLoudnessMeter.h"
#include "audio/TestToneGenerator.h"
#include "persistence/ProjectStore.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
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
  juce::String instanceId;
  juce::String cueId;
  juce::String outputLabel;
  bool loop = false;
  juce::String label;
  juce::String busId;
  double progress = 0.0; // 0..1
  double positionSec = 0.0;
  double lengthSec = 0.0;
  bool playing = false;
  bool paused = false;
  bool fadingOut = false;
  double gainDbTemp = 0.0;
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
  float momentaryLufs = -70.0f;
  float shortTermLufs = -70.0f;
  float integratedLufs = -70.0f;
  float truePeakDb = -70.0f;
  float truePeakHoldDb = -70.0f;
  bool limiterEnabled = false;
  double limiterCeilingDb = -1.0;
};

/** Região de reprodução de uma cue. Valores por omissão tocam o ficheiro inteiro, sem fade.
    Contrato: ver audio/PlayRegionLimits.h — endSec == 0 → EOF; endSec > 0 limita
    (mín. 50 ms se end <= start). fadeOutSec só no fim sem loop com end explícito. */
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
  /** Message thread: rebuild VST3 host insert chains and close edit-controller views.
      CueDeck "bus" here is a master mix bus — not a VST3 IComponent BusInfo. */
  void setBuses(const std::vector<cuedeck::persistence::BusDefinition>& buses);
  /** Open the edit controller view (IPlugView) for an insert. Message thread only.
      Window owned by the engine; destroyed when the chain is rebuilt. */
  bool showBusPluginEditor(const juce::String& busId, int index, juce::String& error);
  /** Close edit-controller views; message thread only. */
  bool closeBusPluginEditors(juce::String& error);
  /** Last load/prepare error for the bus insert chain (IAudioProcessor setup); empty if OK. */
  juce::String getBusPluginChainError(const juce::String& busId) const;
  /** True when the bus has VST3 processors loaded and prepared (sample rate / block size). */
  bool isBusPluginChainActive(const juce::String& busId) const;
  /** Capture IComponent state (Base64) for a loaded insert; false if no instance. */
  bool getBusPluginStateXml(const juce::String& busId, int effectIndex, juce::String& outState) const;
  /** Write IComponent state of all loaded inserts back into bus definitions. */
  void capturePluginStatesInto(std::vector<cuedeck::persistence::BusDefinition>& buses) const;
  /** Message thread: user closed a VST3 edit-controller view. */
  std::function<void()> onPluginEditorClosed;
  void setRouting(const std::vector<cuedeck::persistence::RoutingEntry>& routing);
  bool playFileToOutputs(const juce::File& file,
                         const std::vector<cuedeck::persistence::BusSend>& sends,
                         const juce::String& label, double gainDb,
                         const juce::String& cueId, const PlayRegion& region,
                         juce::String& error);
  void stopCue(const juce::String& cueId);
  void stopVoiceInstance(const juce::String& instanceId);
  /**
   * Fade-out linear até silêncio e liberta a voz.
   * fadeSec <= 0: stop imediato (sem a rampa de ~100 ms de stopCue / Stop All).
   */
  void fadeOutAndStopCue(const juce::String& cueId, double fadeSec);
  void pauseResumeCue(const juce::String& cueId);
  void pauseResumeVoiceInstance(const juce::String& instanceId);
  void setLiveVoiceGainDb(const juce::String& instanceId, double gainDb);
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
  /** Actualiza os envios de uma voz em reprodução (níveis da aba Saídas do inspetor). */
  void setLiveCueSends(const juce::String& cueId,
                       const std::vector<cuedeck::persistence::BusSend>& sends);

  /** Chamado na thread de mensagens quando uma voz chega ao fim da região sozinha.
      Stop e Panic não disparam. O handler não corre com o lock do callback. */
  void setNaturalEndHandler(std::function<void(const juce::String& cueId)> handler);
  /** Prefetch: amostras de read-ahead se a cue estiver Ready (0 = frio). */
  void setWarmReadAheadProvider(std::function<int(const juce::String& cueId)> provider);

  /** Conta a duração de uma Wait na audio thread. durationSec <= 0 dispara já o fim natural.
      Stop e Panic cancelam sem disparar. */
  void armWait(const juce::String& cueId, double durationSec);
  void cancelWait(const juce::String& cueId);
  void cancelAllWaits();
  bool applyDeviceSetup(int sampleRate,
                        int bufferSize,
                        const juce::String& preferredDeviceName,
                        juce::String& error);

  /** Aplica até 4 slots: master → deviceManager; satélites → FIFO/ASRC. Sem fallback silencioso. */
  bool applyDeviceSlots(const std::vector<cuedeck::persistence::DeviceSlotDefinition>& slots,
                        int sampleRate,
                        int bufferSize,
                        juce::String& error);
  int masterSlotIndex() const noexcept { return masterSlot; }
  bool isSlotOpen(int slotIndex) const noexcept;
  juce::String slotStatus(int slotIndex) const;
  int getSlotOutputChannelCount(int slotIndex) const;
  juce::StringArray getSlotOutputChannelNames(int slotIndex) const;
  juce::String getSlotDeviceName(int slotIndex) const;

  /** Compat: abre satélite no primeiro slot não-mestre (tipicamente slot 1). */
  bool openSecondaryOutput(const juce::String& deviceName,
                           int sampleRate,
                           int bufferSize,
                           juce::String& error);
  void closeSecondaryOutput();
  juce::String secondaryStatus() const;
  bool hasSecondaryOpen() const noexcept;
  std::uint64_t secondaryOverflowFrames() const noexcept;
  std::uint64_t secondaryUnderflowBlocks() const noexcept;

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
  /** Pausa vozes a tocar e devolve os cueIds afectados (para retoma selectiva). */
  std::vector<juce::String> pauseAllCapturingIds();
  /** Retoma apenas as vozes ainda em uso cujo cueId está na lista (ignora PANIC). */
  void resumeCueIds(const std::vector<juce::String>& cueIds);
  void panic();
  void clearPanic();

  /** Tom de teste (Ensaio): ponteiro opcional; processado no fim do callback no master. */
  void setTestToneGenerator(cuedeck::audio::TestToneGenerator* tone) noexcept { testTone_ = tone; }
  void stopTestTone() noexcept;

  int activeVoiceCount() const;
  int maxVoices() const noexcept { return kMaxVoices; }
  juce::String deviceStatus() const;
  /** Falso se o callback do PA parou ou a abertura falhou. Sem auto-fallback. */
  bool isPrimaryDeviceOpen() const noexcept { return primaryDeviceOpen.load(); }
  bool isPanicked() const noexcept { return panicked.load(); }
  /** Blocos em que o callback não obteve o lock (emitiu silêncio em vez de esperar). */
  std::uint64_t getAudioLockMissCount() const noexcept { return audioLockMissCount.load(std::memory_order_relaxed); }
  int sampleRate() const noexcept { return currentSampleRate; }
  int bufferSize() const noexcept { return currentBlockSize; }

  std::vector<VoiceSnapshot> getVoiceSnapshots() const;
  /** Contagens decrescentes das Wait activas (não dispara AutoFollow). */
  std::vector<WaitSnapshot> getActiveWaits() const;
  std::vector<BusMeter> getBusMeters() const;
  void resetBusLoudness(const juce::String& busId);
  void resetAllBusLoudness();
  /** Lista de dispositivos (cacheada; scanForDevices só quando forceRescan). */
  juce::StringArray getAvailableDeviceNames(bool forceRescan = false);
  /** Invalida a cache de nomes (após abrir/fechar dispositivo). */
  void invalidateDeviceNameCache() noexcept;
  /** Nome do dispositivo principal (master clock) aberto; vazio se fechado. */
  juce::String getPrimaryDeviceName() const;
  /** Número de saídas físicas reportadas pelo master clock (0 se fechado). */
  int getPrimaryOutputChannelCount() const;
  /** Nomes dos canais de saída do master (índice 0 = canal físico 1 na UI). */
  juce::StringArray getPrimaryOutputChannelNames() const;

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
    juce::String instanceId;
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

  std::atomic<std::uint64_t> nextVoiceInstance { 1 };

  void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                        int numInputChannels,
                                        float* const* outputChannelData,
                                        int numOutputChannels,
                                        int numSamples,
                                        const juce::AudioIODeviceCallbackContext& context) override;
  void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
  void audioDeviceStopped() override;
  void handleAsyncUpdate() override;

  /** Garante que os buffers de trabalho têm capacidade para blockSize amostras.
      Chamado fora do callback; nunca dentro dele. */
  void ensureScratchCapacity(int blockSize, int sampleRate);

  /** Buffer de trabalho por voz, pré-alocado. O callback só o redimensiona sem realocar. */
  juce::AudioBuffer<float> voiceScratch;
  bool scratchReady = false;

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
  /** PREVIEW nunca pode ser somado ao PA por omissão: protege por id e por role. */
  bool isPreviewBus(const juce::String& busId) const;
  int resolveSlotIndex(const juce::String& endpointId) const noexcept;
  int firstSatelliteIndex() const noexcept;

  std::array<std::unique_ptr<DeviceSlotEndpoint>, cuedeck::persistence::kMaxDeviceSlots> satelliteSlots {};
  std::array<std::vector<float>, cuedeck::persistence::kMaxDeviceSlots> satelliteMixBuffers {};
  int masterSlot = 0;
  std::vector<float> masterToRecord;
  MasterRecorder masterRecorder;
  TestToneGenerator* testTone_ { nullptr };
  juce::AudioBuffer<float> testToneScratch;

  juce::AudioDeviceManager deviceManager;
  juce::StringArray deviceNamesCache;
  bool deviceNamesCacheValid = false;
  juce::AudioFormatManager formatManager;
  /** Thread de read-ahead para BufferingAudioSource (obrigatória se readAhead > 0). */
  juce::TimeSliceThread transportReadAheadThread { "CueDeckTransport" };
  std::array<Voice, kMaxVoices> voices {};
  std::vector<cuedeck::persistence::BusDefinition> buses;
  std::vector<cuedeck::persistence::RoutingEntry> outputRouting;
  std::vector<BusFadeState> busFades;
  // Um buffer estéreo por bus, criado fora do callback e protegido por lock.
  std::vector<std::unique_ptr<juce::AudioBuffer<float>>> busScratch;
  int busScratchCapacity = 0;

  // Host insert chains per CueDeck master bus (VST3 IComponent + IAudioProcessor via JUCE).
  std::map<juce::String, std::unique_ptr<PluginChain>> busPluginChains;
  bool pluginEditorOperation = false; // Apenas na message thread.

  mutable juce::CriticalSection lock;
  std::function<void(const juce::String& cueId)> naturalEndHandler;
  std::function<int(const juce::String& cueId)> warmReadAheadProvider;
  std::vector<juce::String> pendingNaturalEnds;
  std::vector<WaitArm> activeWaits;
  std::atomic<bool> panicked { false };
  std::atomic<bool> primaryDeviceOpen { false };
  std::atomic<std::uint64_t> audioLockMissCount { 0 };
  int currentSampleRate = 48000;
  int currentBlockSize = 256;
  juce::String status { "inicializando" };

  // Lugares de medidor para mais buses. O perfil de 32 masters ainda não foi medido.
  static constexpr int kMeterSlots = 32;
  std::array<std::atomic<float>, kMeterSlots> meterPeakL {};
  std::array<std::atomic<float>, kMeterSlots> meterPeakR {};
  std::array<LiveLoudnessMeter, kMeterSlots> liveLoudness {};
};
}

#include "audio/AudioEngine.h"
#include "audio/PlayRegionLimits.h"
#include "plugins/Vst3Processor.h"
#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace cuedeck::audio
{
AudioEngine::AudioEngine()
{
  formatManager.registerBasicFormats();
  pendingNaturalEnds.reserve(8);
  masterToRecord.assign((size_t) DeviceSlotEndpoint::kFifoFrames * 2, 0.0f);
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    satelliteSlots[(size_t) i] = std::make_unique<DeviceSlotEndpoint>();
    satelliteMixBuffers[(size_t) i].assign((size_t) DeviceSlotEndpoint::kFifoFrames * 8, 0.0f);
  }
  for (auto& m : meterPeakL) m.store(0.0f);
  for (auto& m : meterPeakR) m.store(0.0f);
}

AudioEngine::~AudioEngine() { shutdown(); }

void AudioEngine::prepare(int sampleRate, int blockSize)
{
  currentSampleRate = sampleRate;
  currentBlockSize = blockSize;
  panicked.store(false);

  // Buffers de trabalho pré-alocados: o callback de áudio não pode alocar memória.
  // Se o dispositivo pedir mais do que o bloco preparado, aloca-se aqui uma vez,
  // fora do callback, e nunca mais no caminho normal.
  ensureScratchCapacity(juce::jmax(blockSize, 1), sampleRate);

  // Primeiro arranque sem nome gravado: o JUCE abre o dispositivo de omissão do sistema.
  // applyDeviceSetup / applyDeviceSlots não substituem um nome pedido por outro altifalante.
  juce::String error = deviceManager.initialiseWithDefaultDevices(0, 2);
  if (error.isNotEmpty())
  {
    primaryDeviceOpen.store(false, std::memory_order_release);
    status = "falha device: " + error;
    return;
  }

  deviceManager.addAudioCallback(this);
  if (auto* d = deviceManager.getCurrentAudioDevice())
  {
    primaryDeviceOpen.store(true, std::memory_order_release);
    status = d->getName() + " OK";
  }
  else
  {
    primaryDeviceOpen.store(false, std::memory_order_release);
    status = cuedeck::u8s(u8"PA em silêncio: nenhum dispositivo aberto. Sem fallback.");
  }
}

void AudioEngine::ensureScratchCapacity(int blockSize, int sampleRate)
{
  currentSampleRate = sampleRate;
  const int wanted = juce::jmax(1, blockSize);
  if (voiceScratch.getNumChannels() != 2 || voiceScratch.getNumSamples() < wanted)
    voiceScratch.setSize(2, wanted, false, true, true);
  scratchReady = true;
}

void AudioEngine::shutdown(){
  closeSecondaryOutput();
  cancelPendingUpdate();
  {
    const juce::ScopedLock sl(lock);
    pendingNaturalEnds.clear();
    naturalEndHandler = nullptr;
  }
  deviceManager.removeAudioCallback(this);
  stopMasterRecording();
  stopAllImmediate();
  deviceManager.closeAudioDevice();
  // Parar read-ahead só depois de libertar as vozes (BufferingAudioSource).
  transportReadAheadThread.stopThread(2000);
  primaryDeviceOpen.store(false, std::memory_order_release);
  status = "parado";
}

bool AudioEngine::showBusPluginEditor(const juce::String& busId, int index, juce::String& error)
{
  using cuedeck::diagnostics::DebugCategory;
  using cuedeck::diagnostics::DebugTrace;

  error.clear();
  DebugTrace::log(DebugCategory::AudioEngine,
                  cuedeck::u8s(u8"Pedido para abrir editor no master ") + busId
                    + cuedeck::u8s(u8", slot ") + juce::String(index + 1) + ".");
  auto* manager = juce::MessageManager::getInstanceWithoutCreating();
  if (manager == nullptr || !manager->isThisTheMessageThread())
  {
    error = cuedeck::u8s(u8"A vista do edit controller só pode ser aberta na thread de mensagens.");
    DebugTrace::log(DebugCategory::AudioEngine,
                    cuedeck::u8s(u8"Abrir editor: return antecipado — fora da thread de mensagens."));
    return false;
  }
  if (pluginEditorOperation)
  {
    error = cuedeck::u8s(u8"Já está em curso uma operação sobre vistas de edit controller.");
    DebugTrace::log(DebugCategory::AudioEngine,
                    cuedeck::u8s(u8"Abrir editor: return antecipado — operação de editor já em curso."));
    return false;
  }
  juce::ScopedValueSetter<bool> guard(pluginEditorOperation, true);
  PluginChain* chain = nullptr;
  {
    const juce::ScopedLock sl(lock);
    const auto it = busPluginChains.find(busId);
    if (it != busPluginChains.end())
      chain = it->second.get();
  }
  if (chain == nullptr)
  {
    error = cuedeck::u8s(u8"O master bus não tem cadeia de inserts VST3 disponível.");
    DebugTrace::log(DebugCategory::AudioEngine,
                    cuedeck::u8s(u8"Abrir editor: falha — cadeia nula no master ") + busId
                      + cuedeck::u8s(u8" (setBuses pode ter sido ignorado)."));
    return false;
  }
  const bool ok = chain->showPluginEditor(index, error);
  DebugTrace::log(DebugCategory::AudioEngine,
                  ok ? (cuedeck::u8s(u8"Editor pedido à cadeia com sucesso (master ") + busId + ").")
                     : (cuedeck::u8s(u8"Abrir editor: falha na cadeia — ")
                        + (error.isNotEmpty() ? error : cuedeck::u8s(u8"sem detalhe."))));
  return ok;
}

bool AudioEngine::closeBusPluginEditors(juce::String& error)
{
  error.clear();
  auto* manager = juce::MessageManager::getInstanceWithoutCreating();
  if (manager == nullptr || !manager->isThisTheMessageThread())
  {
    error = cuedeck::u8s(u8"As vistas de edit controller só podem ser fechadas na thread de mensagens.");
    return false;
  }
  if (pluginEditorOperation)
  {
    error = cuedeck::u8s(u8"Já está em curso uma operação sobre vistas de edit controller.");
    return false;
  }
  juce::ScopedValueSetter<bool> guard(pluginEditorOperation, true);
  for (auto& chain : busPluginChains)
    chain.second->closePluginEditors();
  return true;
}

void AudioEngine::setBuses(const std::vector<cuedeck::persistence::BusDefinition>& next)
{
  using cuedeck::diagnostics::DebugCategory;
  using cuedeck::diagnostics::DebugTrace;

  auto* manager = juce::MessageManager::getInstanceWithoutCreating();
  // Correção: não descartar a cadeia em silêncio — reagendar na message thread.
  if (manager != nullptr && ! manager->isThisTheMessageThread())
  {
    DebugTrace::log(DebugCategory::AudioEngine,
                    cuedeck::u8s(u8"setBuses fora da thread de mensagens — a reagendar (evita cadeia nula)."));
    juce::MessageManager::callAsync([this, next]
    {
      setBuses(next);
    });
    return;
  }
  if (pluginEditorOperation)
  {
    DebugTrace::log(DebugCategory::AudioEngine,
                    cuedeck::u8s(u8"setBuses adiado: operação de editor em curso (evita return antecipado)."));
    juce::MessageManager::callAsync([this, next]
    {
      setBuses(next);
    });
    return;
  }
  juce::ScopedValueSetter<bool> guard(pluginEditorOperation, true);

  // Rebuild insert chains outside the audio lock (VST3 IComponent load / IAudioProcessor prepare).
  const int scratchSamples = juce::jmax(1, currentBlockSize);
  const bool deviceOpen = primaryDeviceOpen.load(std::memory_order_acquire);
  std::vector<cuedeck::persistence::BusDefinition> nextBuses = next;
  std::vector<BusFadeState> nextFades;
  std::vector<std::unique_ptr<juce::AudioBuffer<float>>> nextScratch;
  std::map<juce::String, std::unique_ptr<PluginChain>> nextChains;
  nextFades.reserve(nextBuses.size());
  nextScratch.reserve(nextBuses.size());

  for (const auto& b : nextBuses)
  {
    nextScratch.push_back(std::make_unique<juce::AudioBuffer<float>>(2, scratchSamples));
    BusFadeState f;
    f.busId = b.id;
    f.currentLin = (float) std::pow(10.0, b.gainDb / 20.0);
    f.targetLin = f.currentLin;
    f.stepPerSample = 0.0f;
    nextFades.push_back(f);

    if (! b.pluginChain.plugins.empty())
    {
      auto chain = std::make_unique<PluginChain>();
      chain->setEditorClosedCallback([this](int)
      {
        if (onPluginEditorClosed)
          onPluginEditorClosed();
      });
      for (const auto& pluginDef : b.pluginChain.plugins)
        chain->addPlugin(pluginDef.pluginIdentifier, pluginDef.name,
                         pluginDef.enabled, pluginDef.stateXml);
      // Padrão host (AudioPluginHost): createPluginInstance no carregamento da cadeia.
      // Não adiar até ao deviceOpen — senão entry.vst3 fica null e o editor nunca abre.
      const double sr = (currentSampleRate > 0) ? (double) currentSampleRate : 48000.0;
      const int bs = (currentBlockSize > 0) ? currentBlockSize : 512;
      juce::String loadError;
      DebugTrace::log(DebugCategory::AudioEngine,
                      cuedeck::u8s(u8"A carregar cadeia de inserts do master ") + b.id
                        + cuedeck::u8s(u8" (") + juce::String((int) b.pluginChain.plugins.size())
                        + cuedeck::u8s(u8" efeitos)."));
      chain->ensureInstancesLoaded(sr, bs, loadError);
      if (loadError.isNotEmpty())
        DebugTrace::log(DebugCategory::AudioEngine,
                        cuedeck::u8s(u8"Cadeia do master ") + b.id
                          + cuedeck::u8s(u8": aviso ao carregar — ") + loadError);
      if (deviceOpen)
        chain->prepareToPlay(sr, bs);
      nextChains[b.id] = std::move(chain);
    }
  }

  std::map<juce::String, std::unique_ptr<PluginChain>> retiredChains;
  {
    const juce::ScopedLock sl(lock);
    buses.swap(nextBuses);
    busFades.swap(nextFades);
    busScratch.swap(nextScratch);
    busScratchCapacity = scratchSamples;
    busPluginChains.swap(nextChains);
    retiredChains.swap(nextChains);
  }

  // Close edit-controller views and destroy retired chains outside the audio lock.
  for (auto& chain : retiredChains)
    if (chain.second != nullptr)
      chain.second->closePluginEditors();
  retiredChains.clear();
}

juce::String AudioEngine::getBusPluginChainError(const juce::String& busId) const
{
  const juce::ScopedLock sl(lock);
  const auto it = busPluginChains.find(busId);
  return it != busPluginChains.end() ? it->second->getLastError() : juce::String();
}

bool AudioEngine::isBusPluginChainActive(const juce::String& busId) const
{
  const juce::ScopedLock sl(lock);
  const auto it = busPluginChains.find(busId);
  return it != busPluginChains.end() && it->second->isPrepared();
}

bool AudioEngine::getBusPluginStateXml(const juce::String& busId, int effectIndex, juce::String& outState) const
{
  outState.clear();
  const juce::ScopedLock sl(lock);
  const auto it = busPluginChains.find(busId);
  if (it == busPluginChains.end() || it->second == nullptr)
    return false;
  return it->second->getPluginStateXml(effectIndex, outState);
}

void AudioEngine::capturePluginStatesInto(std::vector<cuedeck::persistence::BusDefinition>& nextBuses) const
{
  const juce::ScopedLock sl(lock);
  for (auto& bus : nextBuses)
  {
    const auto it = busPluginChains.find(bus.id);
    if (it == busPluginChains.end() || it->second == nullptr)
      continue;
    auto& effects = bus.pluginChain.plugins;
    for (int i = 0; i < (int) effects.size(); ++i)
    {
      juce::String state;
      if (it->second->getPluginStateXml(i, state) && state.isNotEmpty())
        effects[(size_t) i].stateXml = state;
    }
  }
}

void AudioEngine::setBusGainDb(const juce::String& busId, double gainDb)
{
  const juce::ScopedLock sl(lock);
  for (auto& b : buses)
    if (b.id == busId) { b.gainDb = gainDb; break; }
  const float lin = (float) std::pow(10.0, gainDb / 20.0);
  for (auto& f : busFades)
  {
    if (f.busId != busId)
      continue;
    f.currentLin = lin;
    f.targetLin = lin;
    f.stepPerSample = 0.0f;
    return;
  }
  busFades.push_back({ busId, lin, lin, 0.0f });
}

void AudioEngine::fadeBusGainDb(const juce::String& busId, double targetDb, double fadeSec)
{
  if (fadeSec <= 0.0 || currentSampleRate <= 0)
  {
    setBusGainDb(busId, targetDb);
    return;
  }

  const juce::ScopedLock sl(lock);
  const float targetLin = (float) std::pow(10.0, targetDb / 20.0);

  BusFadeState* fade = nullptr;
  for (auto& f : busFades)
  {
    if (f.busId == busId)
    {
      fade = &f;
      break;
    }
  }
  if (fade == nullptr)
  {
    float startLin = 1.0f;
    for (const auto& b : buses)
      if (b.id == busId)
        startLin = (float) std::pow(10.0, b.gainDb / 20.0);
    busFades.push_back({ busId, startLin, startLin, 0.0f });
    fade = &busFades.back();
  }

  for (auto& b : buses)
    if (b.id == busId)
      b.gainDb = targetDb; // UI/documento vê o alvo; o áudio rampa currentLin

  fade->targetLin = targetLin;
  const float samples = (float) (fadeSec * (double) currentSampleRate);
  if (samples < 1.0f || std::abs(fade->targetLin - fade->currentLin) < 1.0e-9f)
  {
    fade->currentLin = targetLin;
    fade->stepPerSample = 0.0f;
    return;
  }
  fade->stepPerSample = (fade->targetLin - fade->currentLin) / samples;
}

void AudioEngine::setBusMuted(const juce::String& busId, bool muted)
{
  const juce::ScopedLock sl(lock);
  for (auto& b : buses)
    if (b.id == busId) { b.muted = muted; return; }
}

void AudioEngine::setBusSolo(const juce::String& busId, bool solo)
{
  const juce::ScopedLock sl(lock);
  for (auto& b : buses)
    if (b.id == busId) { b.solo = solo; return; }
}

double AudioEngine::getBusGainDb(const juce::String& busId) const
{
  const juce::ScopedLock sl(lock);
  for (const auto& b : buses)
    if (b.id == busId) return b.gainDb;
  return 0.0;
}

bool AudioEngine::isBusMuted(const juce::String& busId) const
{
  const juce::ScopedLock sl(lock);
  for (const auto& b : buses)
    if (b.id == busId) return b.muted;
  return false;
}

bool AudioEngine::isBusSolo(const juce::String& busId) const
{
  const juce::ScopedLock sl(lock);
  for (const auto& b : buses)
    if (b.id == busId) return b.solo;
  return false;
}

void AudioEngine::stopCue(const juce::String& cueId)
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.cueId == cueId)
    {
      v.stopping = true;
      v.fadeStep = -v.fadeGain / (float) juce::jmax(1, currentSampleRate / 10);
    }
}

void AudioEngine::stopVoiceInstance(const juce::String& instanceId)
{
  if (instanceId.isEmpty())
    return;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.instanceId == instanceId)
    {
      v.stopping = true;
      v.fadeStep = -v.fadeGain / (float) juce::jmax(1, currentSampleRate / 10);
      return;
    }
}

void AudioEngine::fadeOutAndStopCue(const juce::String& cueId, double fadeSec)
{
  if (cueId.isEmpty())
    return;

  const juce::ScopedLock sl(lock);
  const double sec = std::isfinite(fadeSec) ? juce::jmax(0.0, fadeSec) : 0.0;
  for (auto& v : voices)
  {
    if (! v.inUse || v.cueId != cueId)
      continue;
    if (sec <= 0.0)
    {
      freeVoice(v);
      continue;
    }
    v.stopping = true;
    const float samples = (float) currentSampleRate * (float) sec;
    v.fadeStep = samples > 0.0f ? (-v.fadeGain / samples) : -1.0f;
  }
}

void AudioEngine::pauseResumeCue(const juce::String& cueId)
{
  const juce::ScopedLock sl(lock);
  bool resume = false;
  for (const auto& v : voices)
    if (v.inUse && v.cueId == cueId && v.paused) resume = true;
  for (auto& v : voices)
    if (v.inUse && v.cueId == cueId) v.paused = ! resume;
}

void AudioEngine::pauseResumeVoiceInstance(const juce::String& instanceId)
{
  if (instanceId.isEmpty())
    return;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    if (! v.inUse || v.instanceId != instanceId)
      continue;
    v.paused = ! v.paused;
    return;
  }
}

void AudioEngine::setLiveVoiceGainDb(const juce::String& instanceId, double gainDb)
{
  if (instanceId.isEmpty())
    return;
  const float lin = (float) std::pow(10.0, gainDb / 20.0);
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    if (! v.inUse || v.instanceId != instanceId)
      continue;
    v.targetVoiceGain.store(lin);
    return;
  }
}

void AudioEngine::setCueLoop(const juce::String& cueId, bool enabled)
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.cueId == cueId) v.loopRegion = enabled;
}

void AudioEngine::freeVoice(Voice& v)
{
  // setSource(nullptr) corta a voz sem esperar pelo callback.
  // transport.stop() dorme até o callback marcar `stopped`, mas o callback
  // precisa de `lock` — e este método já corre com `lock` tomado
  // (ou dentro do próprio callback).
  v.transport.setSource(nullptr);
  v.source.reset();
  v.sends.clear();
  v.inUse = false;
  v.paused = false;
  v.stopping = false;
  v.loopRegion = false;
  v.voiceGain = 1.0f;
  v.fadeGain = 1.0f;
  v.fadeStep = 0.0f;
  v.fadeInGain = 1.0f;
  v.fadeInSec = 0.0;
  v.fadeOutSec = 0.0;
  v.blockOriginSec = 0.0;
  v.renderedInBlock = 0;
  v.loopRestartSample = -1;
  v.loopedOnce = false;
  v.regionStartSec = 0.0;
  v.regionEndSec = 0.0;
  v.label = {};
  v.cueId = {};
  v.instanceId = {};
  v.lengthSec = 0.0;
  v.targetVoiceGain.store(1.0f);
}

bool AudioEngine::playFile(const juce::File& file,
                           const juce::String& busId,
                           const juce::String& label,
                           juce::String& error)
{
  return playFile(file, busId, label, 0.0, {}, error);
}

bool AudioEngine::playFile(const juce::File& file,
                           const juce::String& busId,
                           const juce::String& label,
                           double gainDb,
                           juce::String& error)
{
  return playFile(file, busId, label, gainDb, {}, error);
}

void AudioEngine::setLiveCueGainDb(const juce::String& cueId, double gainDb)
{
  if (cueId.isEmpty())
    return;
  const float linear = (float) std::pow(10.0, gainDb / 20.0);
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.cueId == cueId)
      v.targetVoiceGain.store(linear);
}

void AudioEngine::setLiveCueSends(const juce::String& cueId,
                                  const std::vector<cuedeck::persistence::BusSend>& sends)
{
  if (cueId.isEmpty() || sends.empty())
    return;
  for (const auto& send : sends)
    if (send.busId.isEmpty() || ! std::isfinite(send.gainDb))
      return;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.cueId == cueId)
      v.sends = sends;
}

void AudioEngine::setNaturalEndHandler(std::function<void(const juce::String&)> handler)
{
  const juce::ScopedLock sl(lock);
  naturalEndHandler = std::move(handler);
}

void AudioEngine::setWarmReadAheadProvider(std::function<int(const juce::String& cueId)> provider)
{
  const juce::ScopedLock sl(lock);
  warmReadAheadProvider = std::move(provider);
}

void AudioEngine::queueNaturalEnd(const juce::String& cueId)
{
  if (cueId.isEmpty() || panicked.load())
    return;
  pendingNaturalEnds.push_back(cueId);
  triggerAsyncUpdate();
}

void AudioEngine::armWait(const juce::String& cueId, double durationSec)
{
  if (cueId.isEmpty() || panicked.load() || durationSec < 0.0)
    return;

  const juce::ScopedLock sl(lock);
  activeWaits.erase(std::remove_if(activeWaits.begin(), activeWaits.end(),
                                   [&](const WaitArm& arm) { return arm.cueId == cueId; }),
                    activeWaits.end());

  const auto samples = (std::int64_t) std::llround(durationSec * (double) juce::jmax(1, currentSampleRate));
  if (samples <= 0)
  {
    queueNaturalEnd(cueId);
    return;
  }

  activeWaits.push_back({ cueId, samples });
}

void AudioEngine::cancelWait(const juce::String& cueId)
{
  if (cueId.isEmpty())
    return;
  const juce::ScopedLock sl(lock);
  activeWaits.erase(std::remove_if(activeWaits.begin(), activeWaits.end(),
                                   [&](const WaitArm& arm) { return arm.cueId == cueId; }),
                    activeWaits.end());
}

void AudioEngine::cancelAllWaits()
{
  const juce::ScopedLock sl(lock);
  activeWaits.clear();
}

void AudioEngine::tickWaits(int numSamples)
{
  if (numSamples <= 0 || activeWaits.empty() || panicked.load())
    return;

  std::vector<juce::String> finished;
  finished.reserve(activeWaits.size());
  for (auto& arm : activeWaits)
  {
    arm.samplesRemaining -= (std::int64_t) numSamples;
    if (arm.samplesRemaining <= 0)
      finished.push_back(arm.cueId);
  }
  activeWaits.erase(std::remove_if(activeWaits.begin(), activeWaits.end(),
                                   [](const WaitArm& arm) { return arm.samplesRemaining <= 0; }),
                    activeWaits.end());
  for (const auto& cueId : finished)
    queueNaturalEnd(cueId);
}

void AudioEngine::handleAsyncUpdate()
{
  std::vector<juce::String> ended;
  std::function<void(const juce::String&)> handler;
  {
    const juce::ScopedLock sl(lock);
    ended.swap(pendingNaturalEnds);
    handler = naturalEndHandler;
  }

  if (handler == nullptr)
    return;
  for (const auto& cueId : ended)
    handler(cueId);
}

bool AudioEngine::playFile(const juce::File& file,
                           const juce::String& busId,
                           const juce::String& label,
                           double gainDb,
                           const juce::String& cueId,
                           juce::String& error)
{
  return playFile(file, busId, label, gainDb, cueId, {}, error);
}

bool AudioEngine::playFile(const juce::File& file,
                           const juce::String& busId,
                           const juce::String& label,
                           double gainDb,
                           const juce::String& cueId,
                           const PlayRegion& region,
                           juce::String& error)
{
  return playFileToOutputs(file, {{ busId, 0.0 }}, label, gainDb, cueId, region, error);
}

void AudioEngine::setRouting(const std::vector<cuedeck::persistence::RoutingEntry>& routing)
{
  const juce::ScopedLock sl(lock);
  outputRouting = routing;
}

bool AudioEngine::playFileToOutputs(const juce::File& file,
                                    const std::vector<cuedeck::persistence::BusSend>& sends,
                                    const juce::String& label, double gainDb,
                                    const juce::String& cueId, const PlayRegion& region,
                                    juce::String& error)
{
  if (sends.empty())
  {
    error = cuedeck::u8s(u8"Selecione pelo menos uma saída para esta cue.");
    return false;
  }
  const auto busId = sends.front().busId;
  if (panicked.load())
  {
    error = cuedeck::u8s(u8"Motor em PANIC; rearme necessário.");
    return false;
  }

  if (! primaryDeviceOpen.load(std::memory_order_acquire))
  {
    error = cuedeck::u8s(u8"PA sem dispositivo aberto. Sem fallback. Reabra em Configurações.");
    return false;
  }

  std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
  if (reader == nullptr)
  {
    error = cuedeck::u8s(u8"Não foi possível ler o ficheiro de áudio.");
    return false;
  }

  const double lengthSec = reader->lengthInSamples / juce::jmax(1.0, reader->sampleRate);
  const float voiceGainLin = (float) std::pow(10.0, gainDb / 20.0);

  double startSec = std::isfinite(region.startSec) ? juce::jmax(0.0, region.startSec) : 0.0;
  double endSec = std::isfinite(region.endSec) ? juce::jmax(0.0, region.endSec) : 0.0;
  const double fadeInSec = std::isfinite(region.fadeInSec) ? juce::jmax(0.0, region.fadeInSec) : 0.0;
  const double fadeOutSec = std::isfinite(region.fadeOutSec) ? juce::jmax(0.0, region.fadeOutSec) : 0.0;
  normalizePlayRegion(startSec, endSec, lengthSec);

  if (lengthSec > 0.05 && startSec >= lengthSec)
  {
    error = cuedeck::u8s(u8"O início da região está para além do fim do ficheiro.");
    return false;
  }

  {
    using cuedeck::diagnostics::DebugCategory;
    using cuedeck::diagnostics::DebugTrace;
    DebugTrace::log(DebugCategory::AudioEngine,
                    cuedeck::u8s(u8"Play «") + label + cuedeck::u8s(u8"» IN=")
                      + juce::String(startSec, 3) + cuedeck::u8s(u8"s OUT=")
                      + (endSec > 0.0 ? juce::String(endSec, 3) + "s" : cuedeck::u8s(u8"EOF"))
                      + cuedeck::u8s(u8" len=") + juce::String(lengthSec, 3) + "s");
  }

  const juce::ScopedLock sl(lock);
  for (const auto& send : sends)
  {
    const auto bus = std::find_if(buses.begin(), buses.end(), [&](const auto& item) { return item.id == send.busId; });
    if (bus == buses.end() || ! std::isfinite(send.gainDb))
    {
      error = cuedeck::u8s(u8"A cue contém uma saída ou um nível de envio inválido.");
      return false;
    }
    if (outputRouting.empty()) continue;
    const auto route = std::find_if(outputRouting.begin(), outputRouting.end(), [&](const auto& item) { return item.busId == send.busId; });
    if (route == outputRouting.end() || route->channels.empty())
    {
      error = cuedeck::u8s(u8"A saída «") + bus->name
              + cuedeck::u8s(u8"» não tem dispositivo disponível. Configure em Configurações → Áudio.");
      return false;
    }
    // wasapi.default é omissão do PA — nunca válido para CLICK/PREVIEW.
    if (route->deviceEndpointId == "dev.wasapi.default"
        && (isPreviewBus(send.busId) || isClickBus(send.busId)))
    {
      error = cuedeck::u8s(u8"A saída «") + bus->name
              + cuedeck::u8s(u8"» não pode usar o endpoint WASAPI por omissão. Configure um slot em Configurações → Áudio.");
      return false;
    }
    const int slot = resolveSlotIndex(route->deviceEndpointId);
    const bool masterOk = slot == masterSlot && primaryDeviceOpen.load(std::memory_order_acquire);
    const bool satOk = slot >= 0 && slot != masterSlot && isSlotOpen(slot);
    if (! masterOk && ! satOk)
    {
      error = cuedeck::u8s(u8"A saída «") + bus->name
              + cuedeck::u8s(u8"» não tem dispositivo disponível. Configure em Configurações → Áudio.");
      return false;
    }
  }
  const int idx = findFreeVoice();
  if (idx < 0)
  {
    // Sem voz livre a cue não arranca. Nenhuma voz em curso é substituída.
    error = cuedeck::u8s(u8"Polifonia esgotada (")
            + juce::String(kMaxVoices)
            + cuedeck::u8s(u8" vozes): não há voz livre. A cue não arranca e nenhuma voz em curso é substituída.");
    return false;
  }

  auto& v = voices[(size_t) idx];
  freeVoice(v);
  v.source = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
  int readAhead = 0;
  if (warmReadAheadProvider && cueId.isNotEmpty())
    readAhead = juce::jmax(0, warmReadAheadProvider(cueId));
  // JUCE: readAhead > 0 exige TimeSliceThread válido (senão BufferingAudioSource rebenta).
  juce::TimeSliceThread* readAheadThread = nullptr;
  if (readAhead > 0)
  {
    if (! transportReadAheadThread.isThreadRunning())
      transportReadAheadThread.startThread(juce::Thread::Priority::background);
    readAheadThread = &transportReadAheadThread;
  }
  const auto* fmtReader = v.source->getAudioFormatReader();
  const double srcRate = (fmtReader != nullptr && fmtReader->sampleRate > 0.0)
                           ? fmtReader->sampleRate
                           : (double) juce::jmax(1, currentSampleRate);
  v.transport.setSource(v.source.get(), readAhead, readAheadThread, srcRate);
  // prepareToPlay debaixo de `lock` não espera pelo callback: só entra no
  // callbackLock do transport. O callback adquire `lock` antes desse
  // callbackLock, por isso não há espera cruzada.
  v.transport.prepareToPlay(currentBlockSize, currentSampleRate);
  v.busId = busId;
  v.sends = sends;
  v.label = label;
  v.cueId = cueId;
  v.instanceId = "v." + juce::String((juce::int64) nextVoiceInstance.fetch_add(1, std::memory_order_relaxed));
  v.lengthSec = lengthSec;
  v.regionStartSec = startSec;
  v.regionEndSec = endSec;
  v.fadeInSec = fadeInSec;
  v.fadeOutSec = fadeOutSec;
  v.loopRegion = region.loop;
  v.inUse = true;
  v.paused = false;
  v.stopping = false;
  v.voiceGain = voiceGainLin;
  v.targetVoiceGain.store(voiceGainLin);
  v.fadeGain = 1.0f;
  v.fadeStep = 0.0f;
  v.fadeInGain = fadeInSec > 0.0 ? 0.0f : 1.0f;
  v.transport.setPosition(startSec);
  v.transport.start();
  return true;
}

bool AudioEngine::applyDeviceSetup(int sampleRate,
                                   int bufferSize,
                                   const juce::String& preferredDeviceName,
                                   juce::String& error)
{
  if (preferredDeviceName.isNotEmpty())
  {
    const auto names = getAvailableDeviceNames();
    if (names.isEmpty() || ! names.contains(preferredDeviceName))
    {
      if (! names.isEmpty())
        deviceManager.closeAudioDevice();
      error = cuedeck::u8s(u8"Dispositivo de áudio «") + preferredDeviceName
              + cuedeck::u8s(u8"» não encontrado. Saída em silêncio.");
      primaryDeviceOpen.store(false, std::memory_order_release);
      status = cuedeck::u8s(u8"dispositivo em silêncio");
      return false;
    }
  }

  auto setup = deviceManager.getAudioDeviceSetup();
  if (preferredDeviceName.isNotEmpty())
    setup.outputDeviceName = preferredDeviceName;

  setup.sampleRate = (double) juce::jmax(1, sampleRate);
  setup.bufferSize = juce::jmax(16, bufferSize);
  setup.useDefaultInputChannels = false;
  setup.inputChannels.clear();
  int outputCount = 2;
  {
    const juce::ScopedLock sl(lock);
    const auto masterId = cuedeck::persistence::deviceSlotId(masterSlot);
    for (const auto& route : outputRouting)
    {
      const auto resolved = cuedeck::persistence::migrateEndpointId(route.deviceEndpointId, masterSlot);
      if (resolved != masterId)
        continue;
      for (const int channel : route.channels)
        outputCount = juce::jmax(outputCount, channel + 1);
    }
  }
  setup.useDefaultOutputChannels = false;
  setup.outputChannels.setRange(0, juce::jlimit(2, 32, outputCount), true);

  const juce::String juceError = deviceManager.setAudioDeviceSetup(setup, true);
  invalidateDeviceNameCache();
  if (juceError.isNotEmpty())
  {
    error = cuedeck::u8s(u8"Falha ao configurar o dispositivo de áudio: ") + juceError;
    primaryDeviceOpen.store(false, std::memory_order_release);
    status = cuedeck::u8s(u8"falha device");
    return false;
  }

  if (auto* d = deviceManager.getCurrentAudioDevice())
  {
    if (preferredDeviceName.isNotEmpty() && d->getName() != preferredDeviceName)
    {
      deviceManager.closeAudioDevice();
      primaryDeviceOpen.store(false, std::memory_order_release);
      error = cuedeck::u8s(u8"O dispositivo aberto não é «") + preferredDeviceName
              + cuedeck::u8s(u8"». Saída em silêncio.");
      status = cuedeck::u8s(u8"dispositivo em silêncio");
      return false;
    }

    currentSampleRate = (int) d->getCurrentSampleRate();
    currentBlockSize = d->getCurrentBufferSizeSamples();
    primaryDeviceOpen.store(true, std::memory_order_release);
    status = d->getName() + " OK";
  }
  else
  {
    currentSampleRate = sampleRate;
    currentBlockSize = bufferSize;
    primaryDeviceOpen.store(false, std::memory_order_release);
    status = preferredDeviceName.isNotEmpty()
               ? cuedeck::u8s(u8"dispositivo em silêncio")
               : cuedeck::u8s(u8"dispositivo OK");
    if (preferredDeviceName.isNotEmpty())
    {
      error = cuedeck::u8s(u8"Não foi possível abrir «") + preferredDeviceName
              + cuedeck::u8s(u8"».");
      return false;
    }
  }

  return true;
}

int AudioEngine::resolveSlotIndex(const juce::String& endpointId) const noexcept
{
  const auto migrated = cuedeck::persistence::migrateEndpointId(endpointId, masterSlot);
  if (! migrated.startsWith("dev.slot."))
    return masterSlot;
  return juce::jlimit(0, cuedeck::persistence::kMaxDeviceSlots - 1,
                      migrated.fromFirstOccurrenceOf("dev.slot.", false, false).getIntValue());
}

int AudioEngine::firstSatelliteIndex() const noexcept
{
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    if (i != masterSlot)
      return i;
  return juce::jlimit(0, cuedeck::persistence::kMaxDeviceSlots - 1, masterSlot == 0 ? 1 : 0);
}

bool AudioEngine::isSlotOpen(int slotIndex) const noexcept
{
  if (! juce::isPositiveAndBelow(slotIndex, cuedeck::persistence::kMaxDeviceSlots))
    return false;
  if (slotIndex == masterSlot)
    return primaryDeviceOpen.load(std::memory_order_acquire);
  return satelliteSlots[(size_t) slotIndex] != nullptr && satelliteSlots[(size_t) slotIndex]->isOpen();
}

juce::String AudioEngine::slotStatus(int slotIndex) const
{
  if (! juce::isPositiveAndBelow(slotIndex, cuedeck::persistence::kMaxDeviceSlots))
    return {};
  if (slotIndex == masterSlot)
    return deviceStatus();
  return satelliteSlots[(size_t) slotIndex] != nullptr ? satelliteSlots[(size_t) slotIndex]->status() : juce::String();
}

int AudioEngine::getSlotOutputChannelCount(int slotIndex) const
{
  if (! juce::isPositiveAndBelow(slotIndex, cuedeck::persistence::kMaxDeviceSlots))
    return 0;
  if (slotIndex == masterSlot)
    return getPrimaryOutputChannelCount();
  return satelliteSlots[(size_t) slotIndex] != nullptr ? satelliteSlots[(size_t) slotIndex]->channelCount() : 0;
}

juce::StringArray AudioEngine::getSlotOutputChannelNames(int slotIndex) const
{
  if (! juce::isPositiveAndBelow(slotIndex, cuedeck::persistence::kMaxDeviceSlots))
    return {};
  if (slotIndex == masterSlot)
    return getPrimaryOutputChannelNames();
  return satelliteSlots[(size_t) slotIndex] != nullptr
           ? satelliteSlots[(size_t) slotIndex]->outputChannelNames()
           : juce::StringArray();
}

juce::String AudioEngine::getSlotDeviceName(int slotIndex) const
{
  if (! juce::isPositiveAndBelow(slotIndex, cuedeck::persistence::kMaxDeviceSlots))
    return {};
  if (slotIndex == masterSlot)
    return getPrimaryDeviceName();
  return satelliteSlots[(size_t) slotIndex] != nullptr ? satelliteSlots[(size_t) slotIndex]->deviceName()
                                                       : juce::String();
}

bool AudioEngine::applyDeviceSlots(const std::vector<cuedeck::persistence::DeviceSlotDefinition>& slots,
                                   int sampleRate,
                                   int bufferSize,
                                   juce::String& error)
{
  error.clear();
  for (auto& sat : satelliteSlots)
    if (sat != nullptr)
      sat->close();

  int newMaster = 0;
  for (int i = 0; i < (int) slots.size() && i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    if (slots[(size_t) i].isMasterClock)
    {
      newMaster = i;
      break;
    }
  masterSlot = newMaster;

  const auto* masterDef = juce::isPositiveAndBelow(masterSlot, (int) slots.size())
                            ? &slots[(size_t) masterSlot]
                            : nullptr;
  const juce::String masterName = masterDef != nullptr ? masterDef->deviceName : juce::String();
  if (! applyDeviceSetup(sampleRate, bufferSize, masterName, error))
    return false;

  // Abrir satélites activos (falha de um não desfaz o master nem os outros já abertos).
  juce::String firstSatError;
  for (int i = 0; i < (int) slots.size() && i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    if (i == masterSlot || ! slots[(size_t) i].enabled || slots[(size_t) i].deviceName.isEmpty())
      continue;
    if (slots[(size_t) i].deviceName == getPrimaryDeviceName())
    {
      if (firstSatError.isEmpty())
        firstSatError = cuedeck::u8s(u8"O slot ") + juce::String(i)
                        + cuedeck::u8s(u8" usa o mesmo dispositivo do master clock.");
      continue;
    }
    juce::String satError;
    const int ch = slots[(size_t) i].openChannelCount > 0 ? slots[(size_t) i].openChannelCount : 2;
    if (! satelliteSlots[(size_t) i]->open(slots[(size_t) i].deviceName, sampleRate, bufferSize, ch, satError)
        && firstSatError.isEmpty())
      firstSatError = satError;
  }
  if (firstSatError.isNotEmpty())
    error = firstSatError; // Master já aberto; erro de satélite é aviso no caller.
  return true;
}

void AudioEngine::closeSecondaryOutput()
{
  const int sat = firstSatelliteIndex();
  if (satelliteSlots[(size_t) sat] != nullptr)
    satelliteSlots[(size_t) sat]->close();
}

bool AudioEngine::openSecondaryOutput(const juce::String& deviceName,
                                      int sampleRate,
                                      int bufferSize,
                                      juce::String& error)
{
  const int sat = firstSatelliteIndex();
  return satelliteSlots[(size_t) sat]->open(deviceName, sampleRate, bufferSize, 2, error);
}

juce::String AudioEngine::secondaryStatus() const
{
  return slotStatus(firstSatelliteIndex());
}

bool AudioEngine::hasSecondaryOpen() const noexcept
{
  return isSlotOpen(firstSatelliteIndex());
}

std::uint64_t AudioEngine::secondaryOverflowFrames() const noexcept
{
  const int sat = firstSatelliteIndex();
  return satelliteSlots[(size_t) sat] != nullptr ? satelliteSlots[(size_t) sat]->overflowFrames() : 0;
}

std::uint64_t AudioEngine::secondaryUnderflowBlocks() const noexcept
{
  const int sat = firstSatelliteIndex();
  return satelliteSlots[(size_t) sat] != nullptr ? satelliteSlots[(size_t) sat]->underflowBlocks() : 0;
}

bool AudioEngine::isClickBus(const juce::String& busId) const
{
  if (busId == "bus.click")
    return true;
  for (const auto& bus : buses)
    if (bus.id == busId && bus.role.equalsIgnoreCase("Click"))
      return true;
  return false;
}

bool AudioEngine::isPreviewBus(const juce::String& busId) const
{
  if (busId == "bus.preview")
    return true;
  for (const auto& bus : buses)
    if (bus.id == busId && bus.role.equalsIgnoreCase("Preview"))
      return true;
  return false;
}

bool AudioEngine::startMasterRecording(const juce::File& directory,
                                       const juce::StringArray& busIds,
                                       int bitDepth,
                                       juce::String& error)
{
  return masterRecorder.start(directory, busIds, currentSampleRate, bitDepth, error);
}

void AudioEngine::stopMasterRecording()
{
  masterRecorder.stop();
}

void AudioEngine::cancelMasterRecording()
{
  masterRecorder.cancel();
}

bool AudioEngine::isMasterRecording() const noexcept
{
  return masterRecorder.isRecording();
}

juce::String AudioEngine::masterRecordingStatus() const
{
  return masterRecorder.status();
}

std::int64_t AudioEngine::masterRecordingDroppedFrames() const noexcept
{
  return masterRecorder.droppedFrames();
}

void AudioEngine::stopAllWithFade(int fadeMs)
{
  stopTestTone();
  const int ms = juce::jmax(1, fadeMs);
  const juce::ScopedLock sl(lock);
  const float samples = (float) currentSampleRate * ((float) ms / 1000.0f);
  const float step = samples > 0.0f ? (-1.0f / samples) : -1.0f;
  for (auto& v : voices)
    if (v.inUse) { v.stopping = true; v.fadeStep = step; }
}

void AudioEngine::stopAllImmediate()
{
  stopTestTone();
  const juce::ScopedLock sl(lock);
  for (auto& v : voices) freeVoice(v);
  activeWaits.clear();
}

void AudioEngine::pauseAll()
{
  (void) pauseAllCapturingIds();
}

std::vector<juce::String> AudioEngine::pauseAllCapturingIds()
{
  std::vector<juce::String> ids;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    if (! v.inUse || v.paused)
      continue;
    if (! v.transport.isPlaying())
      continue;
    // A pausa é a flag `paused`: o callback deixa de puxar áudio.
    // transport.stop() espera pelo callback enquanto temos `lock`.
    v.paused = true;
    if (v.cueId.isNotEmpty())
      ids.push_back(v.cueId);
  }
  return ids;
}

void AudioEngine::resumeAll()
{
  if (panicked.load()) return;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.paused) { v.transport.start(); v.paused = false; }
}

void AudioEngine::resumeCueIds(const std::vector<juce::String>& cueIds)
{
  if (panicked.load() || cueIds.empty())
    return;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    if (! v.inUse || ! v.paused || v.cueId.isEmpty())
      continue;
    for (const auto& id : cueIds)
    {
      if (id == v.cueId)
      {
        v.transport.start();
        v.paused = false;
        break;
      }
    }
  }
}

void AudioEngine::stopTestTone() noexcept
{
  if (testTone_ != nullptr)
    testTone_->setEnabled(false);
}

void AudioEngine::panic()
{
  panicked.store(true);
  stopTestTone();
  stopAllImmediate();
  {
    const juce::ScopedLock sl(lock);
    pendingNaturalEnds.clear();
    activeWaits.clear();
  }
  cancelPendingUpdate();
  status = "PANIC";
}

void AudioEngine::clearPanic()
{
  panicked.store(false);
  if (auto* d = deviceManager.getCurrentAudioDevice())
    status = d->getName() + " OK";
  else
    status = "WASAPI/default OK";
}

int AudioEngine::activeVoiceCount() const
{
  const juce::ScopedLock sl(lock);
  int n = 0;
  for (const auto& v : voices) if (v.inUse) ++n;
  return n;
}

juce::String AudioEngine::deviceStatus() const { return status; }

std::vector<VoiceSnapshot> AudioEngine::getVoiceSnapshots() const
{
  const juce::ScopedLock sl(lock);
  std::vector<VoiceSnapshot> out;
  for (const auto& v : voices)
  {
    if (! v.inUse) continue;
    VoiceSnapshot s;
    s.instanceId = v.instanceId;
    s.label = v.label;
    s.busId = v.busId;
    s.cueId = v.cueId;
    s.loop = v.loopRegion;
    s.lengthSec = resolvedRegionEndSec(v.regionStartSec, v.regionEndSec, v.lengthSec);
    const double end = s.lengthSec;
    s.lengthSec = juce::jmax(0.0, end - v.regionStartSec);
    s.positionSec = juce::jlimit(0.0, s.lengthSec, v.transport.getCurrentPosition() - v.regionStartSec);
    s.progress = s.lengthSec > 0.0 ? juce::jlimit(0.0, 1.0, s.positionSec / s.lengthSec) : 0.0;
    juce::StringArray outputs;
    for (const auto& send : v.sends)
      for (const auto& bus : buses)
        if (bus.id == send.busId) outputs.add(bus.name);
    s.outputLabel = outputs.joinIntoString(" + ");
    s.playing = v.transport.isPlaying() && ! v.paused;
    s.paused = v.paused;
    s.fadingOut = v.stopping || (v.fadeStep < 0.0f);
    s.gainDbTemp = (v.voiceGain > 1.0e-8f) ? (20.0 * std::log10((double) v.voiceGain)) : -120.0;
    out.push_back(s);
  }
  return out;
}

std::vector<WaitSnapshot> AudioEngine::getActiveWaits() const
{
  const juce::ScopedLock sl(lock);
  std::vector<WaitSnapshot> out;
  const double sr = currentSampleRate > 0 ? (double) currentSampleRate : 48000.0;
  for (const auto& arm : activeWaits)
  {
    WaitSnapshot s;
    s.cueId = arm.cueId;
    s.remainingSec = juce::jmax(0.0, (double) arm.samplesRemaining / sr);
    out.push_back(s);
  }
  return out;
}

std::vector<BusMeter> AudioEngine::getBusMeters() const
{
  std::vector<BusMeter> out;
  const juce::ScopedLock sl(lock);
  for (size_t i = 0; i < buses.size() && i < meterPeakL.size(); ++i)
  {
    BusMeter m;
    m.busId = buses[i].id;
    m.peakL = meterPeakL[i].load();
    m.peakR = meterPeakR[i].load();
    m.momentaryLufs = liveLoudness[i].momentaryLufs();
    m.shortTermLufs = liveLoudness[i].shortTermLufs();
    m.integratedLufs = liveLoudness[i].integratedLufs();
    m.truePeakDb = liveLoudness[i].truePeakDb();
    m.truePeakHoldDb = liveLoudness[i].truePeakHoldDb();
    m.limiterEnabled = buses[i].masterLimiterEnabled;
    m.limiterCeilingDb = buses[i].masterLimiterCeilingDb;
    out.push_back(m);
  }
  return out;
}

void AudioEngine::resetBusLoudness(const juce::String& busId)
{
  const juce::ScopedLock sl(lock);
  for (size_t i = 0; i < buses.size() && i < liveLoudness.size(); ++i)
  {
    if (buses[i].id == busId)
    {
      liveLoudness[i].resetAll();
      return;
    }
  }
}

void AudioEngine::resetAllBusLoudness()
{
  const juce::ScopedLock sl(lock);
  for (auto& m : liveLoudness)
    m.resetAll();
}

void AudioEngine::invalidateDeviceNameCache() noexcept
{
  deviceNamesCacheValid = false;
  deviceNamesCache.clear();
}

juce::StringArray AudioEngine::getAvailableDeviceNames(bool forceRescan)
{
  if (! forceRescan && deviceNamesCacheValid)
    return deviceNamesCache;

  juce::StringArray names;
  for (auto* t : deviceManager.getAvailableDeviceTypes())
  {
    t->scanForDevices();
    names.addArray(t->getDeviceNames(false));
  }
  names.removeDuplicates(false);
  deviceNamesCache = names;
  deviceNamesCacheValid = true;
  return names;
}

juce::String AudioEngine::getPrimaryDeviceName() const
{
  if (auto* device = deviceManager.getCurrentAudioDevice())
    return device->getName();
  return {};
}

int AudioEngine::getPrimaryOutputChannelCount() const
{
  if (auto* device = deviceManager.getCurrentAudioDevice())
    return device->getOutputChannelNames().size();
  return 0;
}

juce::StringArray AudioEngine::getPrimaryOutputChannelNames() const
{
  if (auto* device = deviceManager.getCurrentAudioDevice())
    return device->getOutputChannelNames();
  return {};
}

int AudioEngine::findFreeVoice() const
{
  for (int i = 0; i < kMaxVoices; ++i)
    if (! voices[(size_t) i].inUse) return i;
  return -1; // pool esgotado: o chamador recusa, não rouba
}

void AudioEngine::tickBusFades(int numSamples)
{
  if (numSamples <= 0)
    return;
  for (auto& f : busFades)
  {
    if (std::abs(f.stepPerSample) < 1.0e-12f)
      continue;
    f.currentLin += f.stepPerSample * (float) numSamples;
    const bool done = (f.stepPerSample > 0.0f && f.currentLin >= f.targetLin)
                      || (f.stepPerSample < 0.0f && f.currentLin <= f.targetLin);
    if (done)
    {
      f.currentLin = f.targetLin;
      f.stepPerSample = 0.0f;
    }
  }
}

float AudioEngine::busGainLinear(const juce::String& busId) const
{
  if (! busAudible(busId))
    return 0.0f;
  for (const auto& f : busFades)
    if (f.busId == busId)
      return f.currentLin;
  for (const auto& b : buses)
    if (b.id == busId)
      return (float) std::pow(10.0, b.gainDb / 20.0);
  return 1.0f;
}

bool AudioEngine::busAudible(const juce::String& busId) const
{
  bool anySolo = false;
  for (const auto& b : buses) if (b.solo) anySolo = true;

  for (const auto& b : buses)
  {
    if (b.id != busId) continue;
    if (b.muted) return false;
    if (anySolo && ! b.solo) return false;
    return true;
  }
  return true;
}

void AudioEngine::decayMeters(int numSamples)
{
  const float decay = std::pow(0.5f, (float) numSamples / (float) juce::jmax(1, currentSampleRate / 4));
  for (size_t i = 0; i < meterPeakL.size(); ++i)
  {
    meterPeakL[i].store(meterPeakL[i].load() * decay);
    meterPeakR[i].store(meterPeakR[i].load() * decay);
  }
}

bool AudioEngine::rewindToRegionStart(Voice& v)
{
  const double regionEnd = resolvedRegionEndSec(v.regionStartSec, v.regionEndSec, v.lengthSec);
  if (! (regionEnd > v.regionStartSec))
    return false;

  v.transport.setPosition(v.regionStartSec);
  if (! v.transport.isPlaying())
    v.transport.start();

  // A volta não leva fade: recomeça no ganho da cue.
  v.fadeInGain = 1.0f;
  v.loopedOnce = true;

  const double halfSample = 0.5 / (double) juce::jmax(1, currentSampleRate);
  return v.transport.getCurrentPosition() + halfSample < regionEnd;
}

float AudioEngine::regionEnvelope(const Voice& v, double filePos) const noexcept
{
  float env = 1.0f;
  if (v.fadeInSec > 0.0)
  {
    const double elapsed = filePos - v.regionStartSec;
    env *= (float) juce::jlimit(0.0, 1.0, elapsed / v.fadeInSec);
  }

  // Sem loop, o fade-out chega a zero no OUT e não passa da região.
  if (! v.loopRegion
      && hasExplicitRegionEnd(v.regionStartSec, v.regionEndSec)
      && v.fadeOutSec > 0.0)
  {
    const double end = resolvedRegionEndSec(v.regionStartSec, v.regionEndSec, v.lengthSec);
    const double remaining = end - filePos;
    env *= (float) juce::jlimit(0.0, 1.0, remaining / v.fadeOutSec);
  }
  return env;
}

bool AudioEngine::pullRegionAudio(Voice& v, juce::AudioBuffer<float>& dest, int numSamples)
{
  // OUT explícito só com end > start; 0 ou end <= start = EOF. Loop volta a IN.
  v.blockOriginSec = v.transport.getCurrentPosition();
  v.renderedInBlock = 0;
  v.loopRestartSample = -1;

  const bool explicitEnd = hasExplicitRegionEnd(v.regionStartSec, v.regionEndSec);
  const double regionEnd = resolvedRegionEndSec(v.regionStartSec, v.regionEndSec, v.lengthSec);
  const bool constrain = v.loopRegion || explicitEnd;

  auto atBoundary = [&](int sampleIndex) -> bool
  {
    if (v.loopRegion && rewindToRegionStart(v))
    {
      if (v.loopRestartSample < 0)
        v.loopRestartSample = sampleIndex;
      return false;
    }
    v.renderedInBlock = sampleIndex;
    return true;
  };

  if (! constrain || numSamples <= 0)
  {
    if (numSamples <= 0)
      return false;

    juce::AudioSourceChannelInfo info(&dest, 0, numSamples);
    v.transport.getNextAudioBlock(info);
    v.renderedInBlock = numSamples;
    return v.lengthSec > 0.05 && v.transport.hasStreamFinished();
  }

  const double halfSample = 0.5 / (double) juce::jmax(1, currentSampleRate);
  int rendered = 0;
  int spins = 0;

  while (rendered < numSamples)
  {
    if (++spins > numSamples + 2)
    {
      v.renderedInBlock = rendered;
      return true;
    }

    const double pos = v.transport.getCurrentPosition();
    if (pos + halfSample >= regionEnd || v.transport.hasStreamFinished())
    {
      if (atBoundary(rendered))
        return true;
      continue;
    }

    const double remainSec = regionEnd - pos;
    int remainSamples = (int) std::floor(remainSec * (double) juce::jmax(1, currentSampleRate));
    if (remainSamples < 1)
    {
      if (atBoundary(rendered))
        return true;
      continue;
    }

    const int chunk = juce::jmin(numSamples - rendered, remainSamples);
    const double posBefore = pos;

    juce::AudioSourceChannelInfo info(&dest, rendered, chunk);
    v.transport.getNextAudioBlock(info);
    rendered += chunk;

    const double posAfter = v.transport.getCurrentPosition();
    const bool atEnd = posAfter + halfSample >= regionEnd || v.transport.hasStreamFinished();
    if (atEnd)
    {
      if (atBoundary(rendered))
        return true;
      continue;
    }

    // Seek/buffer (ex. MP3 a meio do ficheiro) pode não avançar a posição num
    // bloco. Antes isto marcava a voz como terminada → «nem chega a reproduzir».
    if (posAfter <= posBefore + 1.0e-9)
    {
      v.renderedInBlock = rendered;
      return v.transport.hasStreamFinished();
    }
  }

  v.renderedInBlock = rendered;
  return false;
}

void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
  currentSampleRate = (int) device->getCurrentSampleRate();
  currentBlockSize = device->getCurrentBufferSizeSamples();
  // Fora do callback: garante capacidade antes de o áudio começar a correr.
  ensureScratchCapacity(currentBlockSize, currentSampleRate);
  if (testTone_ != nullptr)
    testTone_->prepare((double) currentSampleRate, currentBlockSize);
  testToneScratch.setSize(2, juce::jmax(1, currentBlockSize), false, false, true);
  for (auto& m : liveLoudness)
    m.prepare((double) currentSampleRate);

  const int scratchSamples = juce::jmax(1, currentBlockSize);
  // prepareToPlay TEM de ficar sob o mesmo lock que setBuses (swap/destruição das cadeias).
  // Ponteiros crus fora do lock → use-after-free / heap 0xC0000374 quando setBuses corre em paralelo.
  {
    const juce::ScopedLock sl(lock);
    busScratchCapacity = scratchSamples;
    for (auto& buffer : busScratch)
      buffer->setSize(2, busScratchCapacity, false, true, true);
    for (auto& chain : busPluginChains)
      if (chain.second != nullptr)
        chain.second->prepareToPlay(currentSampleRate, currentBlockSize);
    for (auto& v : voices)
      v.transport.prepareToPlay(currentBlockSize, currentSampleRate);
    // Satélites: capacidade fixa para o callback nunca fazer assign/new.
    for (int si = 0; si < cuedeck::persistence::kMaxDeviceSlots; ++si)
    {
      if (si == masterSlot || satelliteSlots[(size_t) si] == nullptr)
        continue;
      const int chCount = juce::jmax(1, satelliteSlots[(size_t) si]->channelCount());
      const size_t needed = (size_t) DeviceSlotEndpoint::kFifoFrames * (size_t) juce::jmax(chCount, 2);
      if (satelliteMixBuffers[(size_t) si].size() < needed)
        satelliteMixBuffers[(size_t) si].assign(needed, 0.0f);
    }
  }

  primaryDeviceOpen.store(true, std::memory_order_release);
  status = device->getName() + " OK";
  // Log fora da thread de dispositivo: alocação + I/O de ficheiro não são RT-safe.
  const auto startedMsg = cuedeck::u8s(u8"Motor de áudio iniciado (") + device->getName()
                        + cuedeck::u8s(u8", ") + juce::String(currentSampleRate) + " Hz, buffer "
                        + juce::String(currentBlockSize) + ").";
  juce::MessageManager::callAsync([startedMsg]
  {
    cuedeck::diagnostics::DebugTrace::log(
      cuedeck::diagnostics::DebugCategory::AudioEngine, startedMsg);
  });
}

void AudioEngine::audioDeviceStopped()
{
  // Relógio do PA perdido: as vozes largam os recursos deste dispositivo.
  // Não se escolhe outro dispositivo. A saída secundária não passa por aqui.
  primaryDeviceOpen.store(false, std::memory_order_release);
  stopTestTone();
  juce::MessageManager::callAsync([]
  {
    cuedeck::diagnostics::DebugTrace::log(
      cuedeck::diagnostics::DebugCategory::AudioEngine,
      cuedeck::u8s(u8"Motor de áudio parado."));
  });
  if (masterRecorder.isRecording())
    stopMasterRecording();
  {
    const juce::ScopedLock sl(lock);
    for (auto& v : voices)
      freeVoice(v);
    for (auto& chain : busPluginChains)
      if (chain.second != nullptr)
        chain.second->releaseResources();
    activeWaits.clear();
  }
  status = cuedeck::u8s(u8"PA parado: dispositivo perdido. Sem fallback. Reabra em Configurações.");
}

void AudioEngine::audioDeviceIOCallbackWithContext(const float* const*,
                                                  int,
                                                  float* const* outputChannelData,
                                                  int numOutputChannels,
                                                  int numSamples,
                                                  const juce::AudioIODeviceCallbackContext&)
{
  for (int ch = 0; ch < numOutputChannels; ++ch)
    if (outputChannelData[ch] != nullptr)
      juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);

  if (panicked.load())
  {
    decayMeters(numSamples);
    if (masterRecorder.isRecording())
    {
      const int n = juce::jmin(numSamples, DeviceSlotEndpoint::kFifoFrames);
      juce::FloatVectorOperations::clear(masterToRecord.data(), n * 2);
      masterRecorder.pushStereo(masterToRecord.data(), n);
    }
    return;
  }

  // Sem alocação no callback (heap 0xC0000374 observado após reinícios do dispositivo).
  // Capacidade insuficiente → silêncio; ensureScratchCapacity só em aboutToStart/prepare.
  if (! scratchReady || voiceScratch.getNumSamples() < numSamples)
  {
    decayMeters(numSamples);
    return;
  }
  auto& temp = voiceScratch;
  temp.setSize(2, numSamples, false, false, true);

  // Nunca esperar: se a UI detém o lock, este bloco fica em silêncio.
  const juce::ScopedTryLock tryLock(lock);
  if (! tryLock.isLocked())
  {
    audioLockMissCount.fetch_add(1, std::memory_order_relaxed);
    decayMeters(numSamples);
    return;
  }

  tickBusFades(numSamples);
  decayMeters(numSamples);
  tickWaits(numSamples);
  const int satFrames = juce::jmin(numSamples, DeviceSlotEndpoint::kFifoFrames);
  const bool recordMasters = masterRecorder.isRecording();
  const int recordFrames = juce::jmin(numSamples, DeviceSlotEndpoint::kFifoFrames);
  for (int si = 0; si < cuedeck::persistence::kMaxDeviceSlots; ++si)
  {
    if (si == masterSlot || satelliteSlots[(size_t) si] == nullptr || ! satelliteSlots[(size_t) si]->isOpen())
      continue;
    const int chCount = juce::jmax(1, satelliteSlots[(size_t) si]->channelCount());
    auto& mix = satelliteMixBuffers[(size_t) si];
    const size_t needed = (size_t) satFrames * (size_t) chCount;
    if (mix.size() < needed)
      continue; // sem realloc no callback — aboutToStart pré-dimensiona
    juce::FloatVectorOperations::clear(mix.data(), (int) needed);
  }
  if (recordMasters)
    juce::FloatVectorOperations::clear(masterToRecord.data(), recordFrames * 2);

  // Nunca redimensionar os buffers de bus no callback. Um bloco inesperadamente
  // maior é silenciado em vez de processar com capacidade insuficiente.
  if (! busScratch.empty() && numSamples > busScratchCapacity)
    return;
  for (auto& buffer : busScratch)
  {
    buffer->setSize(2, numSamples, false, false, true);
    buffer->clear();
  }

  for (auto& v : voices)
  {
    if (! v.inUse || v.paused) continue;

    temp.clear();
    const bool alreadyLooped = v.loopedOnce;
    const bool regionDone = pullRegionAudio(v, temp, numSamples);
    const double sampleSec = 1.0 / (double) juce::jmax(1, currentSampleRate);

    for (int i = 0; i < numSamples; ++i)
    {
      if (v.stopping)
      {
        v.fadeGain += v.fadeStep;
        if (v.fadeGain <= 0.0f) v.fadeGain = 0.0f;
      }
      const float target = v.targetVoiceGain.load();
      const float step = 0.0008f;
      if (v.voiceGain < target)
        v.voiceGain = juce::jmin(target, v.voiceGain + step);
      else if (v.voiceGain > target)
        v.voiceGain = juce::jmax(target, v.voiceGain - step);

      float env = 1.0f;
      if (i < v.renderedInBlock)
      {
        const bool atFullGain = alreadyLooped
                                || (v.loopRestartSample >= 0 && i >= v.loopRestartSample);
        env = atFullGain ? 1.0f : regionEnvelope(v, v.blockOriginSec + (double) i * sampleSec);
      }
      const float g = v.fadeGain * v.voiceGain * env;
      for (int ch = 0; ch < temp.getNumChannels(); ++ch)
        temp.getWritePointer(ch)[i] *= g;
    }

    const bool finished = regionDone;
    if (v.stopping && v.fadeGain <= 0.0f)
    {
      freeVoice(v);
      continue;
    }

    for (const auto& send : v.sends)
    {
      size_t busIndex = buses.size();
      for (size_t bi = 0; bi < buses.size(); ++bi)
        if (buses[bi].id == send.busId) { busIndex = bi; break; }
      if (busIndex == buses.size())
        continue;
      const float sendGain = (float) std::pow(10.0, send.gainDb / 20.0);
      for (int ch = 0; ch < 2; ++ch)
        busScratch[busIndex]->addFrom(ch, 0, temp, ch, 0, numSamples, sendGain);
    }

    if (finished)
    {
      // Stop marca stopping; Panic liberta a voz sem passar por aqui.
      // Loop não acaba: a região recomeça e não chega a finished.
      if (! v.stopping && ! v.loopRegion)
        queueNaturalEnd(v.cueId);
      freeVoice(v);
    }
  }

  for (size_t bi = 0; bi < buses.size(); ++bi)
  {
    const auto& bus = buses[bi];
    auto& buffer = *busScratch[bi];
    const auto chain = busPluginChains.find(bus.id);
    if (chain != busPluginChains.end())
      chain->second->processBlock(buffer);

    const bool isClick = isClickBus(bus.id);
    const bool isPreview = isPreviewBus(bus.id);
    const cuedeck::persistence::RoutingEntry* route = nullptr;
    for (const auto& entry : outputRouting)
      if (entry.busId == bus.id) { route = &entry; break; }

    int slotIndex = masterSlot;
    if (route != nullptr)
    {
      // wasapi.default nunca alimenta CLICK/PREVIEW (protecção de monitor).
      if (route->deviceEndpointId == "dev.wasapi.default" && (isClick || isPreview))
        slotIndex = -1;
      else
        slotIndex = resolveSlotIndex(route->deviceEndpointId);
    }
    else if (isClick || isPreview)
      slotIndex = -1; // Sem rota: click/preview não herdam o master.

    const bool toMaster = slotIndex == masterSlot;
    const bool toSatellite = slotIndex >= 0 && slotIndex != masterSlot
                             && satelliteSlots[(size_t) slotIndex] != nullptr
                             && satelliteSlots[(size_t) slotIndex]->isOpen();
    const int satChannels = toSatellite ? juce::jmax(1, satelliteSlots[(size_t) slotIndex]->channelCount()) : 0;

    const bool recordBus = recordMasters && masterRecorder.shouldRecordBus(bus.id, &bus.role);
    const float gain = busGainLinear(bus.id);
    const bool mono = route != nullptr && (route->channels.size() == 1
                      || (route->channels.size() == 2 && route->channels[0] == route->channels[1]));
    const bool limitOn = bus.masterLimiterEnabled;
    const float ceilingLin = (float) std::pow(10.0, bus.masterLimiterCeilingDb / 20.0);
    float peaks[2] { 0.0f, 0.0f };
    // Buffer pós-fader (+ teto) para medição LUFS no ponto enviado à saída.
    auto* outL = buffer.getWritePointer(0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : outL;
    for (int i = 0; i < numSamples; ++i)
    {
      float sL = outL[i] * gain * (mono ? 0.5f : 1.0f);
      float sR = outR[i] * gain * (mono ? 0.5f : 1.0f);
      if (limitOn)
      {
        sL = softLimitSample(sL, ceilingLin);
        sR = softLimitSample(sR, ceilingLin);
      }
      outL[i] = sL;
      outR[i] = sR;
      peaks[0] = juce::jmax(peaks[0], std::abs(sL));
      peaks[1] = juce::jmax(peaks[1], std::abs(sR));
    }
    for (int ch = 0; ch < 2; ++ch)
    {
      const float* src = buffer.getReadPointer(ch);
      const int channel = route != nullptr
                            ? (ch < (int) route->channels.size() ? route->channels[(size_t) ch]
                               : (route->channels.size() == 1 ? route->channels.front() : -1))
                            : ch;
      for (int i = 0; i < numSamples; ++i)
      {
        const float sample = src[i];
        if (toMaster && juce::isPositiveAndBelow(channel, numOutputChannels)
            && outputChannelData[channel] != nullptr)
          outputChannelData[channel][i] += sample;
        if (toSatellite && channel >= 0 && channel < satChannels && i < satFrames)
          satelliteMixBuffers[(size_t) slotIndex][(size_t) i * (size_t) satChannels + (size_t) channel] += sample;
        if (recordBus && i < recordFrames)
          masterToRecord[(size_t) i * 2 + (size_t) ch] += sample;
      }
    }
    if (bi < meterPeakL.size())
    {
      meterPeakL[bi].store(juce::jmax(meterPeakL[bi].load(), peaks[0]));
      meterPeakR[bi].store(juce::jmax(meterPeakR[bi].load(), peaks[1]));
      liveLoudness[bi].process(buffer.getReadPointer(0),
                               buffer.getNumChannels() > 1 ? buffer.getReadPointer(1) : nullptr,
                               numSamples);
    }
  }

  for (int si = 0; si < cuedeck::persistence::kMaxDeviceSlots; ++si)
  {
    if (si == masterSlot || satelliteSlots[(size_t) si] == nullptr || ! satelliteSlots[(size_t) si]->isOpen())
      continue;
    satelliteSlots[(size_t) si]->pushInterleaved(satelliteMixBuffers[(size_t) si].data(), satFrames);
  }
  if (recordMasters)
    masterRecorder.pushStereo(masterToRecord.data(), recordFrames);

  // Tom de teste → master (após buses). Scratch estéreo: ch0=L, ch1=R — não colapsar
  // R no L (evitar jmin(ch, nCh-1) quando nCh==1, que enviava o mesmo buffer aos dois outs).
  if (testTone_ != nullptr && testTone_->isEnabled() && numOutputChannels > 0 && numSamples > 0
      && testToneScratch.getNumChannels() >= 2
      && testToneScratch.getNumSamples() >= numSamples)
  {
    testToneScratch.clear();
    testTone_->process(testToneScratch);
    const int srcCh = testToneScratch.getNumChannels();
    const int mixCh = juce::jmin(2, numOutputChannels);
    for (int ch = 0; ch < mixCh; ++ch)
    {
      if (outputChannelData[ch] == nullptr || ch >= srcCh)
        continue;
      juce::FloatVectorOperations::add(outputChannelData[ch],
                                       testToneScratch.getReadPointer(ch),
                                       numSamples);
    }
  }
}

}

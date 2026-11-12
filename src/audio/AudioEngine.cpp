#include "audio/AudioEngine.h"
#include "app/Utf8.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace cuedeck::audio
{
AudioEngine::AudioEngine()
  : secondaryCallback(*this)
{
  formatManager.registerBasicFormats();
  pendingNaturalEnds.reserve(8);
  secondaryFifoData.assign((size_t) kSecondaryFifoFrames * 2, 0.0f);
  clickToSecondary.assign((size_t) kSecondaryFifoFrames * 2, 0.0f);
  masterToRecord.assign((size_t) kSecondaryFifoFrames * 2, 0.0f);
  // Correcção por ocupação (máx. 2 frames/bloco) + resample linear.
  secondaryAsrc.configure(kSecondaryFifoFrames, 2);
  secondaryAsrcIn.assign((size_t) kSecondaryFifoFrames * 2, 0.0f);
  secondaryAsrcOut.assign((size_t) kSecondaryFifoFrames * 2, 0.0f);
  secondaryStatusText = cuedeck::u8s(u8"Saída secundária fechada.");
  for (auto& m : meterPeakL) m.store(0.0f);
  for (auto& m : meterPeakR) m.store(0.0f);
}

AudioEngine::~AudioEngine() { shutdown(); }

void AudioEngine::prepare(int sampleRate, int blockSize)
{
  currentSampleRate = sampleRate;
  currentBlockSize = blockSize;
  panicked.store(false);

  // Primeiro arranque sem nome gravado: o JUCE abre o dispositivo de omissão do sistema.
  // applyDeviceSetup e openSecondaryOutput não substituem um nome pedido por outro altifalante.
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

void AudioEngine::shutdown()
{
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
  primaryDeviceOpen.store(false, std::memory_order_release);
  status = "parado";
}

void AudioEngine::setBuses(const std::vector<cuedeck::persistence::BusDefinition>& next)
{
  const juce::ScopedLock sl(lock);
  buses = next;
  busFades.clear();
  for (const auto& b : buses)
  {
    BusFadeState f;
    f.busId = b.id;
    f.currentLin = (float) std::pow(10.0, b.gainDb / 20.0);
    f.targetLin = f.currentLin;
    f.stepPerSample = 0.0f;
    busFades.push_back(f);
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

void AudioEngine::pauseResumeCue(const juce::String& cueId)
{
  const juce::ScopedLock sl(lock);
  bool resume = false;
  for (const auto& v : voices)
    if (v.inUse && v.cueId == cueId && v.paused) resume = true;
  for (auto& v : voices)
    if (v.inUse && v.cueId == cueId) v.paused = ! resume;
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

void AudioEngine::setNaturalEndHandler(std::function<void(const juce::String&)> handler)
{
  const juce::ScopedLock sl(lock);
  naturalEndHandler = std::move(handler);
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

  if (lengthSec > 0.05 && startSec >= lengthSec)
  {
    error = cuedeck::u8s(u8"O início da região está para além do fim do ficheiro.");
    return false;
  }

  if (lengthSec > 0.0 && endSec > lengthSec)
    endSec = lengthSec;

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
    const bool primary = route != outputRouting.end()
                         && (route->deviceEndpointId == "dev.primary"
                             || (route->deviceEndpointId == "dev.wasapi.default" && ! isClickBus(send.busId) && send.busId != "bus.preview"));
    const bool secondary = route != outputRouting.end() && route->deviceEndpointId == "dev.secondary" && secondaryOpen.load()
                           && secondaryStatus().startsWith(route->deviceLabel + " @ ");
    const auto* currentDevice = deviceManager.getCurrentAudioDevice();
    if (primary && route->deviceEndpointId == "dev.primary" && currentDevice != nullptr
        && currentDevice->getName() != route->deviceLabel)
    {
      error = cuedeck::u8s(u8"O dispositivo configurado para esta saída não está aberto.");
      return false;
    }
    if (route == outputRouting.end() || route->channels.empty() || (! primary && ! secondary))
    {
      error = cuedeck::u8s(u8"A saída «") + bus->name + cuedeck::u8s(u8"» não tem dispositivo disponível. Configure-a em Saídas.");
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
  v.transport.setSource(v.source.get(), 0, nullptr, v.source->getAudioFormatReader()->sampleRate);
  // prepareToPlay debaixo de `lock` não espera pelo callback: só entra no
  // callbackLock do transport. O callback adquire `lock` antes desse
  // callbackLock, por isso não há espera cruzada.
  v.transport.prepareToPlay(currentBlockSize, currentSampleRate);
  v.busId = busId;
  v.sends = sends;
  v.label = label;
  v.cueId = cueId;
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
    for (const auto& route : outputRouting)
      if (route.deviceEndpointId == "dev.primary")
        for (const int channel : route.channels) outputCount = juce::jmax(outputCount, channel + 1);
  }
  setup.useDefaultOutputChannels = false;
  setup.outputChannels.setRange(0, juce::jlimit(2, 32, outputCount), true);

  const juce::String juceError = deviceManager.setAudioDeviceSetup(setup, true);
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

void AudioEngine::setSecondaryStatus(const juce::String& text)
{
  const juce::ScopedLock sl(secondaryStatusLock);
  secondaryStatusText = text;
}

juce::String AudioEngine::secondaryStatus() const
{
  const juce::ScopedLock sl(secondaryStatusLock);
  return secondaryStatusText;
}

void AudioEngine::closeSecondaryOutput()
{
  secondaryFeed.store(false, std::memory_order_release);
  secondaryOpen.store(false, std::memory_order_release);
  secondaryDeviceManager.removeAudioCallback(&secondaryCallback);
  {
    const juce::ScopedLock sl(lock);
    secondaryFifo.reset();
  }
  secondaryDeviceManager.closeAudioDevice();
  secondaryOverflowFramesCount.store(0, std::memory_order_relaxed);
  secondaryUnderflowBlocksCount.store(0, std::memory_order_relaxed);
  secondaryAsrc.resetCounters();
  setSecondaryStatus(cuedeck::u8s(u8"Saída secundária fechada."));
}

bool AudioEngine::openSecondaryOutput(const juce::String& deviceName,
                                      int sampleRate,
                                      int bufferSize,
                                      juce::String& error)
{
  closeSecondaryOutput();

  if (deviceName.isEmpty())
  {
    error = cuedeck::u8s(u8"Nome do dispositivo secundário em falta. Saída em silêncio.");
    setSecondaryStatus(error);
    return false;
  }

  const auto names = getAvailableDeviceNames();
  if (! names.contains(deviceName))
  {
    error = cuedeck::u8s(u8"Dispositivo secundário «") + deviceName
            + cuedeck::u8s(u8"» não encontrado. Saída em silêncio.");
    setSecondaryStatus(error);
    return false;
  }

  juce::AudioDeviceManager::AudioDeviceSetup setup;
  setup.outputDeviceName = deviceName;
  setup.inputDeviceName.clear();
  setup.sampleRate = (double) juce::jmax(1, sampleRate);
  setup.bufferSize = juce::jmax(16, bufferSize);
  setup.useDefaultInputChannels = false;
  setup.useDefaultOutputChannels = false;
  setup.inputChannels.clear();
  setup.outputChannels.setRange(0, 2, true);

  // selectDefaultDeviceOnFailure = false: se o nome falhar, não abre as colunas de omissão.
  const juce::String juceError = secondaryDeviceManager.initialise(0, 2, nullptr, false, deviceName, &setup);
  auto* device = secondaryDeviceManager.getCurrentAudioDevice();
  if (juceError.isNotEmpty() || device == nullptr || device->getName() != deviceName)
  {
    secondaryDeviceManager.removeAudioCallback(&secondaryCallback);
    secondaryDeviceManager.closeAudioDevice();
    error = juceError.isNotEmpty()
              ? cuedeck::u8s(u8"Não foi possível abrir a saída secundária: ") + juceError
              : cuedeck::u8s(u8"A saída secundária não abriu «") + deviceName
                  + cuedeck::u8s(u8"». Lado em silêncio.");
    setSecondaryStatus(error);
    return false;
  }

  {
    const juce::ScopedLock sl(lock);
    secondaryFifo.reset();
  }
  secondaryOverflowFramesCount.store(0, std::memory_order_relaxed);
  secondaryUnderflowBlocksCount.store(0, std::memory_order_relaxed);
  secondaryAsrc.resetCounters();
  secondaryAsrc.configure(kSecondaryFifoFrames, 2);
  secondaryDeviceManager.addAudioCallback(&secondaryCallback);
  secondaryOpen.store(true, std::memory_order_release);
  secondaryFeed.store(true, std::memory_order_release);

  const int openedRate = (int) device->getCurrentSampleRate();
  juce::String note = device->getName() + " @ " + juce::String(openedRate)
                      + cuedeck::u8s(u8" Hz. ASRC por ocupação + resample linear (≤2 frames/bloco); sem sincronismo de amostra com o PA.");
  if (openedRate != sampleRate)
  {
    note += cuedeck::u8s(u8" Taxa pedida ") + juce::String(sampleRate)
            + cuedeck::u8s(u8" Hz ≠ taxa aberta ") + juce::String(openedRate) + " Hz.";
  }
  setSecondaryStatus(note);
  return true;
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

void AudioEngine::pushSecondaryFrames(const float* interleaved, int numFrames) noexcept
{
  if (! secondaryFeed.load(std::memory_order_acquire) || interleaved == nullptr || numFrames <= 0)
    return;

  int written = 0;
  while (written < numFrames)
  {
    const int freeFrames = secondaryFifo.getFreeSpace();
    if (freeFrames <= 0)
      break;

    const int chunk = juce::jmin(numFrames - written, freeFrames);
    const auto scope = secondaryFifo.write(chunk);
    if (scope.blockSize1 > 0)
      std::memcpy(secondaryFifoData.data() + (size_t) scope.startIndex1 * 2,
                  interleaved + (size_t) written * 2,
                  sizeof(float) * (size_t) scope.blockSize1 * 2);
    if (scope.blockSize2 > 0)
      std::memcpy(secondaryFifoData.data() + (size_t) scope.startIndex2 * 2,
                  interleaved + (size_t) (written + scope.blockSize1) * 2,
                  sizeof(float) * (size_t) scope.blockSize2 * 2);
    written += chunk;
  }

  if (written < numFrames)
  {
    secondaryOverflowFramesCount.fetch_add((std::uint64_t) (numFrames - written),
                                           std::memory_order_relaxed);
  }
}

void AudioEngine::renderSecondaryOutput(float* const* outputChannelData,
                                        int numOutputChannels,
                                        int numSamples) noexcept
{
  for (int ch = 0; ch < numOutputChannels; ++ch)
    if (outputChannelData[ch] != nullptr)
      juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);

  if (! secondaryFeed.load(std::memory_order_acquire) || numSamples <= 0 || numOutputChannels <= 0)
    return;

  const int ready = secondaryFifo.getNumReady();
  const int correction = secondaryAsrc.recommendCorrection(ready, numSamples);

  // correction < 0 → consumir mais (drenar). correction > 0 → consumir menos.
  int framesToRead = numSamples - correction;
  framesToRead = juce::jlimit(1, juce::jmin(ready, (int) secondaryAsrcIn.size() / 2), framesToRead);

  if (secondaryFifo.getNumReady() < framesToRead)
  {
    secondaryUnderflowBlocksCount.fetch_add(1, std::memory_order_relaxed);
    const int stale = secondaryFifo.getNumReady();
    if (stale > 0)
      secondaryFifo.read(stale);
    return;
  }

  const auto scope = secondaryFifo.read(framesToRead);
  int filled = 0;
  auto copyRange = [&](int frameIndex, int frameCount)
  {
    if (frameCount <= 0)
      return;
    std::memcpy(secondaryAsrcIn.data() + (size_t) filled * 2,
                secondaryFifoData.data() + (size_t) frameIndex * 2,
                sizeof(float) * (size_t) frameCount * 2);
    filled += frameCount;
  };
  copyRange(scope.startIndex1, scope.blockSize1);
  copyRange(scope.startIndex2, scope.blockSize2);

  if (filled <= 0)
    return;

  if ((int) secondaryAsrcOut.size() < numSamples * 2)
    return;

  if (! resampleLinearStereo(secondaryAsrcIn.data(), filled,
                             secondaryAsrcOut.data(), numSamples))
    return;

  for (int i = 0; i < numSamples; ++i)
  {
    const float left = secondaryAsrcOut[(size_t) i * 2];
    const float right = secondaryAsrcOut[(size_t) i * 2 + 1];
    if (outputChannelData[0] != nullptr)
      outputChannelData[0][i] = left;
    if (numOutputChannels > 1 && outputChannelData[1] != nullptr)
      outputChannelData[1][i] = right;
  }
}

void AudioEngine::SecondaryOutputCallback::audioDeviceIOCallbackWithContext(const float* const*,
                                                                            int,
                                                                            float* const* outputChannelData,
                                                                            int numOutputChannels,
                                                                            int numSamples,
                                                                            const juce::AudioIODeviceCallbackContext&)
{
  engine.renderSecondaryOutput(outputChannelData, numOutputChannels, numSamples);
}

void AudioEngine::SecondaryOutputCallback::audioDeviceStopped()
{
  // O click deixa de ser alimentado. As vozes do PA ficam: não há stopAllImmediate.
  engine.secondaryFeed.store(false, std::memory_order_release);
  engine.secondaryOpen.store(false, std::memory_order_release);
  engine.setSecondaryStatus(cuedeck::u8s(u8"Saída secundária parada. O click fica em silêncio."));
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
  const int ms = juce::jmax(1, fadeMs);
  const juce::ScopedLock sl(lock);
  const float samples = (float) currentSampleRate * ((float) ms / 1000.0f);
  const float step = samples > 0.0f ? (-1.0f / samples) : -1.0f;
  for (auto& v : voices)
    if (v.inUse) { v.stopping = true; v.fadeStep = step; }
}

void AudioEngine::stopAllImmediate()
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices) freeVoice(v);
  activeWaits.clear();
}

void AudioEngine::pauseAll()
{
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
  {
    if (! v.inUse || ! v.transport.isPlaying())
      continue;
    // A pausa é a flag `paused`: o callback deixa de puxar áudio.
    // transport.stop() espera pelo callback enquanto temos `lock`.
    v.paused = true;
  }
}

void AudioEngine::resumeAll()
{
  if (panicked.load()) return;
  const juce::ScopedLock sl(lock);
  for (auto& v : voices)
    if (v.inUse && v.paused) { v.transport.start(); v.paused = false; }
}

void AudioEngine::panic()
{
  panicked.store(true);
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
    s.label = v.label;
    s.busId = v.busId;
    s.cueId = v.cueId;
    s.loop = v.loopRegion;
    s.lengthSec = v.regionEndSec > v.regionStartSec ? v.regionEndSec : v.lengthSec;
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
    out.push_back(m);
  }
  return out;
}

juce::StringArray AudioEngine::getAvailableDeviceNames()
{
  juce::StringArray names;
  for (auto* t : deviceManager.getAvailableDeviceTypes())
  {
    t->scanForDevices();
    names.addArray(t->getDeviceNames(false));
  }
  names.removeDuplicates(false);
  return names;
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
  const double regionEnd = v.regionEndSec > v.regionStartSec ? v.regionEndSec : v.lengthSec;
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

  // Sem loop, o fade-out chega a zero em endSec e não passa da região.
  const bool explicitEnd = v.regionEndSec > v.regionStartSec;
  if (! v.loopRegion && explicitEnd && v.fadeOutSec > 0.0)
  {
    const double remaining = v.regionEndSec - filePos;
    env *= (float) juce::jlimit(0.0, 1.0, remaining / v.fadeOutSec);
  }
  return env;
}

bool AudioEngine::pullRegionAudio(Voice& v, juce::AudioBuffer<float>& dest, int numSamples)
{
  // endSec > startSec limita a região; 0 toca até ao fim do ficheiro.
  // Com loop, a voz volta a startSec em ganho cheio em vez de ser libertada.
  v.blockOriginSec = v.transport.getCurrentPosition();
  v.renderedInBlock = 0;
  v.loopRestartSample = -1;

  const bool explicitEnd = v.regionEndSec > v.regionStartSec;
  const double regionEnd = explicitEnd ? v.regionEndSec : v.lengthSec;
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

    if (posAfter <= posBefore + 1.0e-9)
    {
      v.renderedInBlock = rendered;
      return true;
    }
  }

  v.renderedInBlock = rendered;
  return false;
}

void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
  currentSampleRate = (int) device->getCurrentSampleRate();
  currentBlockSize = device->getCurrentBufferSizeSamples();
  primaryDeviceOpen.store(true, std::memory_order_release);
  {
    const juce::ScopedLock sl(lock);
    for (auto& v : voices)
      v.transport.prepareToPlay(currentBlockSize, currentSampleRate);
  }
  status = device->getName() + " OK";
}

void AudioEngine::audioDeviceStopped()
{
  // Relógio do PA perdido: as vozes largam os recursos deste dispositivo.
  // Não se escolhe outro dispositivo. A saída secundária não passa por aqui.
  primaryDeviceOpen.store(false, std::memory_order_release);
  if (masterRecorder.isRecording())
    stopMasterRecording();
  {
    const juce::ScopedLock sl(lock);
    for (auto& v : voices)
      freeVoice(v);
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
      const int n = juce::jmin(numSamples, kSecondaryFifoFrames);
      juce::FloatVectorOperations::clear(masterToRecord.data(), n * 2);
      masterRecorder.pushStereo(masterToRecord.data(), n);
    }
    return;
  }

  juce::AudioBuffer<float> temp(2, numSamples);
  const juce::ScopedLock sl(lock);
  tickBusFades(numSamples);
  decayMeters(numSamples);
  tickWaits(numSamples);
  const bool feedSecondary = secondaryFeed.load(std::memory_order_acquire);
  const int secondaryFrames = juce::jmin(numSamples, kSecondaryFifoFrames);
  const bool recordMasters = masterRecorder.isRecording();
  const int recordFrames = juce::jmin(numSamples, kSecondaryFifoFrames);
  if (feedSecondary)
    juce::FloatVectorOperations::clear(clickToSecondary.data(), secondaryFrames * 2);
  if (recordMasters)
    juce::FloatVectorOperations::clear(masterToRecord.data(), recordFrames * 2);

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
      const bool isClick = isClickBus(send.busId);
      const cuedeck::persistence::RoutingEntry* route = nullptr;
      for (const auto& entry : outputRouting)
        if (entry.busId == send.busId) { route = &entry; break; }
      const bool secondary = route != nullptr && route->deviceEndpointId == "dev.secondary";
      const bool primary = route != nullptr
                           && (route->deviceEndpointId == "dev.primary"
                               || (route->deviceEndpointId == "dev.wasapi.default"
                                   && ! isClick && send.busId != "bus.preview"));
      const bool legacyPrimary = outputRouting.empty() && ! isClick && send.busId != "bus.preview";
      const bool legacySecondary = outputRouting.empty() && isClick;
      const juce::String* busRole = nullptr;
      size_t busIndex = buses.size();
      for (size_t bi = 0; bi < buses.size(); ++bi)
        if (buses[bi].id == send.busId) { busIndex = bi; busRole = &buses[bi].role; break; }
      if (busIndex == buses.size())
        continue;
      const bool recordBus = recordMasters && masterRecorder.shouldRecordBus(send.busId, busRole);
      const float gain = busGainLinear(send.busId) * (float) std::pow(10.0, send.gainDb / 20.0);
      float peaks[2] { 0.0f, 0.0f };
      for (int ch = 0; ch < 2; ++ch)
      {
        const float* src = temp.getReadPointer(ch);
        const int channel = route != nullptr
                              ? (ch < (int) route->channels.size() ? route->channels[(size_t) ch] : (route->channels.size() == 1 ? route->channels.front() : -1))
                              : ch;
        for (int i = 0; i < numSamples; ++i)
        {
          const bool mono = route != nullptr && (route->channels.size() == 1 || (route->channels.size() == 2 && route->channels[0] == route->channels[1]));
          const float sample = src[i] * gain * (mono ? 0.5f : 1.0f);
          if ((primary || legacyPrimary) && juce::isPositiveAndBelow(channel, numOutputChannels)
              && outputChannelData[channel] != nullptr)
            outputChannelData[channel][i] += sample;
          if ((secondary || legacySecondary) && feedSecondary && channel >= 0 && channel < 2 && i < secondaryFrames)
            clickToSecondary[(size_t) i * 2 + (size_t) channel] += sample;
          if (recordBus && i < recordFrames)
            masterToRecord[(size_t) i * 2 + (size_t) ch] += sample;
          peaks[ch] = juce::jmax(peaks[ch], std::abs(sample));
        }
      }
      if (busIndex < meterPeakL.size())
      {
        meterPeakL[busIndex].store(juce::jmax(meterPeakL[busIndex].load(), peaks[0]));
        meterPeakR[busIndex].store(juce::jmax(meterPeakR[busIndex].load(), peaks[1]));
      }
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

  if (feedSecondary)
    pushSecondaryFrames(clickToSecondary.data(), secondaryFrames);
  if (recordMasters)
    masterRecorder.pushStereo(masterToRecord.data(), recordFrames);
}
}

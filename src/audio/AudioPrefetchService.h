#pragma once

#include "persistence/ProjectStore.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace cuedeck::audio
{
enum class PrefetchState
{
  Preparing,
  Ready,
  Unavailable
};

struct PrefetchEntry
{
  juce::String cueId;
  juce::String mediaPath;
  PrefetchState state = PrefetchState::Unavailable;
  juce::String detail;
  int readAheadSamples = 0;
};

/**
 * Prepara as próximas cues de áudio em worker thread (abrir/descodificar início).
 * A message thread só agenda; o callback de áudio não bloqueia.
 */
class AudioPrefetchService final : private juce::Thread
{
public:
  AudioPrefetchService();
  ~AudioPrefetchService() override;

  void updateStandby(const std::vector<cuedeck::persistence::CueDefinition>& cues,
                     int standbyIndex,
                     const juce::File& mediaRoot);

  PrefetchEntry statusFor(const juce::String& cueId) const;
  juce::String statusStringFor(const juce::String& cueId) const;
  /** Se Ready, devolve read-ahead sugerido (>0); senão 0. */
  int warmReadAheadSamples(const juce::String& cueId) const;

  static juce::String stateLabel(PrefetchState s);

private:
  void run() override;
  void requestStopWorker();

  struct Job
  {
    juce::String cueId;
    juce::String mediaPath;
    juce::File file;
    double startSec = 0.0;
    int generation = 0;
  };

  mutable juce::CriticalSection lock;
  std::unordered_map<std::string, PrefetchEntry> byId;
  std::vector<Job> queue;
  std::atomic<int> generation { 0 };
  /** Assinatura da última fila agendada — evita re-prefetch a 15 Hz. */
  juce::String lastScheduleKey;
  juce::AudioFormatManager formats;
};
}

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

namespace cuedeck::audio
{
struct LoudnessEstimateResult
{
  /** Estimativa RMS → LUFS aproximado (não é ITU-R BS.1770). */
  double integratedLufsApprox = -70.0;
  /** Pico absoluto em dBFS (true-peak aproximado, sem oversampling completo). */
  double truePeakDbApprox = -70.0;
  bool ok = false;
};

/**
 * Stub offline: loudness integrado aproximado (RMS) + true-peak simples.
 * Rótulo de UI deve indicar «estimativa».
 */
bool estimateLoudnessOffline(const juce::File& audioFile,
                             LoudnessEstimateResult& out,
                             juce::String& error);

/** Ganho em dB para aproximar alvo LUFS (estimativa). */
double gainDbToReachTargetLufs(double currentLufsApprox, double targetLufs);
}

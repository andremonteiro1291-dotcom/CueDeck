#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

namespace cuedeck::audio
{
struct LoudnessEstimateResult
{
  /** Integrated loudness (EBU R128 / ITU-R BS.1770-4 via libebur128). */
  double integratedLufsApprox = -70.0;
  /** Short-term loudness (3 s), se disponível. */
  double shortTermLufsApprox = -70.0;
  /** True peak (dBTP) com oversampling libebur128. */
  double truePeakDbApprox = -70.0;
  bool ok = false;
};

/**
 * Análise offline EBU R128 (libebur128, MIT).
 * startSec/endSec limitam a região; endSec <= startSec = até ao fim do ficheiro.
 */
bool estimateLoudnessOffline(const juce::File& audioFile,
                             LoudnessEstimateResult& out,
                             juce::String& error,
                             double startSec = 0.0,
                             double endSec = 0.0);

/** Offset em dB para atingir o alvo LUFS (positivo = aumentar, negativo = reduzir). */
double gainDbToReachTargetLufs(double currentLufsApprox, double targetLufs);
}

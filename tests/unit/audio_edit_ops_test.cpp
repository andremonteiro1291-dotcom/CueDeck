#include "audio/AudioEditModel.h"

#include <cmath>
#include <iostream>

int main()
{
  using namespace cuedeck::audio;

  // 10 s @ 48 kHz mono-equivalente em amostras por canal.
  constexpr int sr = 48000;
  constexpr int64_t tenSec = (int64_t) sr * 10;
  auto doc = AudioEditDocument::fromLegacyRegion(0.0, 10.0, 10.0, sr, 2);
  if (doc.totalSamples() != tenSec)
  {
    std::cerr << "init_samples " << (long long) doc.totalSamples() << "\n";
    return 1;
  }

  // Remover [3,5) → 8 s = 384000
  {
    auto d = doc;
    if (! AudioEditOps::deleteRange(d, (int64_t) sr * 3, (int64_t) sr * 5)
        || d.totalSamples() != (int64_t) sr * 8)
    {
      std::cerr << "delete_range_failed " << (long long) d.totalSamples() << "\n";
      return 1;
    }
  }

  // Silenciar [3,5) → mantém 480000
  {
    auto d = doc;
    if (! AudioEditOps::silenceRange(d, (int64_t) sr * 3, (int64_t) sr * 5)
        || d.totalSamples() != tenSec)
    {
      std::cerr << "silence_range_failed\n";
      return 1;
    }
  }

  // Manter só [3,5) → 96000
  {
    auto d = doc;
    if (! AudioEditOps::keepRange(d, (int64_t) sr * 3, (int64_t) sr * 5)
        || d.totalSamples() != (int64_t) sr * 2)
    {
      std::cerr << "keep_range_failed " << (long long) d.totalSamples() << "\n";
      return 1;
    }
  }

  // −6 dB ≈ 0.501 linear (só valida que a operação regista pontos).
  {
    auto d = doc;
    if (! AudioEditOps::applyGainDb(d, (int64_t) sr * 3, (int64_t) sr * 5, -6.0))
    {
      std::cerr << "gain_failed\n";
      return 1;
    }
    bool found = false;
    for (const auto& g : d.gainPoints)
      if (std::abs(g.gainDb - (-6.0)) < 1.0e-9)
        found = true;
    if (! found)
    {
      std::cerr << "gain_point_missing\n";
      return 1;
    }
    const double linear = std::pow(10.0, -6.0 / 20.0);
    if (std::abs(linear - 0.501187) > 0.001)
    {
      std::cerr << "linear_gain_check\n";
      return 1;
    }
  }

  juce::String err;
  AudioEditDocument round;
  if (! AudioEditOps::fromVar(AudioEditOps::toVar(doc), round, err)
      || round.totalSamples() != tenSec)
  {
    std::cerr << "roundtrip_failed " << err << "\n";
    return 1;
  }

  std::cout << "audio_edit_ops_ok\n";
  return 0;
}

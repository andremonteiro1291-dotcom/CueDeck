#include "audio/LiveLoudnessMeter.h"

#include <cmath>
#include <iostream>
#include <vector>

int main()
{
  cuedeck::audio::LiveLoudnessMeter meter;
  constexpr int sr = 48000;
  meter.prepare((double) sr);

  // 1 kHz sine @ −20 dBFS ≈ −23 LUFS ballpark after K-weight.
  const double amp = std::pow(10.0, -20.0 / 20.0);
  const double inc = 2.0 * 3.141592653589793 * 1000.0 / (double) sr;
  double phase = 0.0;
  std::vector<float> L(sr), R(sr);
  for (int i = 0; i < sr; ++i)
  {
    const float s = (float) (std::sin(phase) * amp);
    phase += inc;
    L[(size_t) i] = s;
    R[(size_t) i] = s;
  }
  for (int b = 0; b < 4; ++b)
    meter.process(L.data(), R.data(), sr);

  if (meter.momentaryLufs() > -10.0f || meter.momentaryLufs() < -40.0f)
  {
    std::cerr << "momentary_out_of_range " << meter.momentaryLufs() << "\n";
    return 1;
  }
  if (meter.truePeakDb() > -18.0f || meter.truePeakDb() < -24.0f)
  {
    std::cerr << "true_peak_out_of_range " << meter.truePeakDb() << "\n";
    return 1;
  }

  const float lim = cuedeck::audio::softLimitSample(2.0f, 0.5f);
  if (std::abs(lim - 0.5f) > 1.0e-5f)
  {
    std::cerr << "soft_limit_failed\n";
    return 1;
  }

  meter.resetAll();
  if (meter.integratedLufs() > -60.0f)
  {
    std::cerr << "reset_failed\n";
    return 1;
  }

  std::cout << "live_loudness_meter_test OK\n";
  return 0;
}

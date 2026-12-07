#include "audio/AsrcLinearResampler.h"

namespace cuedeck::audio
{
bool resampleLinearInterleaved(const float* interleavedIn,
                               int framesIn,
                               float* interleavedOut,
                               int framesOut,
                               int channels) noexcept
{
  if (interleavedIn == nullptr || interleavedOut == nullptr
      || framesIn <= 0 || framesOut <= 0 || channels <= 0)
    return false;

  if (framesIn == framesOut)
  {
    for (int i = 0; i < framesOut * channels; ++i)
      interleavedOut[i] = interleavedIn[i];
    return true;
  }

  if (framesIn == 1)
  {
    for (int i = 0; i < framesOut; ++i)
      for (int ch = 0; ch < channels; ++ch)
        interleavedOut[i * channels + ch] = interleavedIn[ch];
    return true;
  }

  const double scale = (double) (framesIn - 1) / (double) (framesOut - 1);
  for (int i = 0; i < framesOut; ++i)
  {
    const double pos = (double) i * scale;
    const int i0 = (int) pos;
    const int i1 = i0 + 1 < framesIn ? i0 + 1 : i0;
    const float frac = (float) (pos - (double) i0);
    for (int ch = 0; ch < channels; ++ch)
    {
      const float a = interleavedIn[i0 * channels + ch];
      const float b = interleavedIn[i1 * channels + ch];
      interleavedOut[i * channels + ch] = a + (b - a) * frac;
    }
  }
  return true;
}

bool resampleLinearStereo(const float* interleavedIn,
                          int framesIn,
                          float* interleavedOut,
                          int framesOut) noexcept
{
  return resampleLinearInterleaved(interleavedIn, framesIn, interleavedOut, framesOut, 2);
}
}

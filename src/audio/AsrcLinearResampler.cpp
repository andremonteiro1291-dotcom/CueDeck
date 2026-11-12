#include "audio/AsrcLinearResampler.h"

namespace cuedeck::audio
{
bool resampleLinearStereo(const float* interleavedIn,
                          int framesIn,
                          float* interleavedOut,
                          int framesOut) noexcept
{
  if (interleavedIn == nullptr || interleavedOut == nullptr || framesIn <= 0 || framesOut <= 0)
    return false;

  if (framesIn == framesOut)
  {
    for (int i = 0; i < framesOut * 2; ++i)
      interleavedOut[i] = interleavedIn[i];
    return true;
  }

  if (framesIn == 1)
  {
    for (int i = 0; i < framesOut; ++i)
    {
      interleavedOut[i * 2] = interleavedIn[0];
      interleavedOut[i * 2 + 1] = interleavedIn[1];
    }
    return true;
  }

  const double scale = (double) (framesIn - 1) / (double) (framesOut - 1);
  for (int i = 0; i < framesOut; ++i)
  {
    const double pos = (double) i * scale;
    const int i0 = (int) pos;
    const int i1 = i0 + 1 < framesIn ? i0 + 1 : i0;
    const float frac = (float) (pos - (double) i0);
    const float l0 = interleavedIn[i0 * 2];
    const float r0 = interleavedIn[i0 * 2 + 1];
    const float l1 = interleavedIn[i1 * 2];
    const float r1 = interleavedIn[i1 * 2 + 1];
    interleavedOut[i * 2] = l0 + (l1 - l0) * frac;
    interleavedOut[i * 2 + 1] = r0 + (r1 - r0) * frac;
  }
  return true;
}
}

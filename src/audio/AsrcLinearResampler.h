#pragma once

namespace cuedeck::audio
{
/** Resample linear estéreo intercalado LRLR… Custo O(numOut). Sem alocar. */
bool resampleLinearStereo(const float* interleavedIn,
                          int framesIn,
                          float* interleavedOut,
                          int framesOut) noexcept;

/** Resample linear intercalado multi-canal. Sem alocar. */
bool resampleLinearInterleaved(const float* interleavedIn,
                               int framesIn,
                               float* interleavedOut,
                               int framesOut,
                               int channels) noexcept;
}

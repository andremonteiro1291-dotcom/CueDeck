#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace cuedeck::sync
{
struct TimecodeFrame
{
  int hours = 0;
  int minutes = 0;
  int seconds = 0;
  int frames = 0;
  int frameRate = 25;
};

/** Taxas suportadas pelo fixture LTC CueDeck (sem libltc). */
bool isSupportedFrameRate(int frameRate) noexcept;

/** Último índice de frame válido: 23 (24fps), 24 (25fps), 29 (30fps). */
int maxFrameIndex(int frameRate) noexcept;

/** Codifica um frame LTC lógico num payload de 80 bits (fixture CueDeck). */
std::vector<std::uint8_t> encodeLtcFrame(const TimecodeFrame& tc);

/** Decodifica o payload; devolve false se sync bits ou taxa inválidos. */
bool decodeLtcFrame(const std::vector<std::uint8_t>& bits, TimecodeFrame& out, std::string& error);

/** Encode → decode e compara (inclui frameRate). */
bool ltcRoundTripOk(const TimecodeFrame& tc, std::string& error);

/**
 * Renderiza um frame LTC como áudio biphase-mark (fixture OUT sintético).
 * Devolve amostras f32 em [-amplitude, +amplitude]. Vazio se taxa/SR inválidos.
 */
std::vector<float> renderLtcAudioFrame(const TimecodeFrame& tc,
                                       int sampleRate,
                                       float amplitude = 0.5f);
}

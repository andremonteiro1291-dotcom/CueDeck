#pragma once

#include <juce_graphics/juce_graphics.h>

#include <cstdint>
#include <vector>

namespace cuedeck::remote
{
/** Matriz QR (1 = módulo escuro). Útil para testes sem depender de Image. */
struct QrMatrix
{
  int size = 0;
  std::vector<std::uint8_t> modules;

  bool empty() const noexcept { return size <= 0 || modules.empty(); }
  bool at(int x, int y) const noexcept;
};

/** Codifica texto (UTF-8) num QR via qrcodegen (Nayuki, MIT). Sem deps de rede. */
QrMatrix encodeMatrix(const juce::String& text);
/** Rasteriza o QR para juce::Image (ARGB, quiet zone incluída). */
juce::Image encodeImage(const juce::String& text, int modulePixels = 6, int quietModules = 2);
}

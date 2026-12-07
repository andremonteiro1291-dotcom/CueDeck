#include "remote/QrCode.h"

#include "qrcodegen.hpp"

namespace cuedeck::remote
{
bool QrMatrix::at(int x, int y) const noexcept
{
  if (x < 0 || y < 0 || x >= size || y >= size)
    return false;
  return modules[(size_t) y * (size_t) size + (size_t) x] != 0;
}

QrMatrix encodeMatrix(const juce::String& text)
{
  QrMatrix out;
  const auto utf8 = text.toStdString();
  try
  {
    const auto qr = qrcodegen::QrCode::encodeText(utf8.c_str(), qrcodegen::QrCode::Ecc::MEDIUM);
    out.size = qr.getSize();
    out.modules.assign((size_t) out.size * (size_t) out.size, 0);
    for (int y = 0; y < out.size; ++y)
      for (int x = 0; x < out.size; ++x)
        if (qr.getModule(x, y))
          out.modules[(size_t) y * (size_t) out.size + (size_t) x] = 1;
  }
  catch (...)
  {
    out = {};
  }
  return out;
}

juce::Image encodeImage(const juce::String& text, int modulePixels, int quietModules)
{
  const auto matrix = encodeMatrix(text);
  if (matrix.empty())
    return {};

  const int mp = juce::jmax(1, modulePixels);
  const int quiet = juce::jmax(0, quietModules);
  const int dim = (matrix.size + quiet * 2) * mp;
  juce::Image image(juce::Image::ARGB, dim, dim, true);
  juce::Graphics g(image);
  g.fillAll(juce::Colours::white);

  for (int y = 0; y < matrix.size; ++y)
  {
    for (int x = 0; x < matrix.size; ++x)
    {
      if (! matrix.at(x, y))
        continue;
      g.setColour(juce::Colours::black);
      g.fillRect((x + quiet) * mp, (y + quiet) * mp, mp, mp);
    }
  }
  return image;
}
}

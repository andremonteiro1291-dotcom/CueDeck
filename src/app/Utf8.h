#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck
{
/** Texto UTF-8 explícito. O construtor juce::String(const char*) é ASCII e parte os acentos. */
inline juce::String u8s(const char8_t* text)
{
  return juce::String(text);
}
}

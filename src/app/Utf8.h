#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck
{
/** Texto de UI em português: força interpretação UTF-8.
    juce::String(const char*) / conversões a partir de char8_t* podem partir acentos
    (mojibake) se o literal não for lido como UTF-8. Usar sempre u8s(u8"…") na UI. */
inline juce::String u8s(const char8_t* text)
{
  return juce::String(juce::CharPointer_UTF8(reinterpret_cast<const char*>(text)));
}

/** Mesmo contrato para literais char* em ficheiros fonte UTF-8 (/utf-8 no MSVC). */
inline juce::String u8s(const char* text)
{
  return juce::String(juce::CharPointer_UTF8(text != nullptr ? text : ""));
}
}

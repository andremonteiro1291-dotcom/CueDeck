#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck
{
/** Texto literal UTF-8 seguro (pt-PT hardcoded).
    Preferir cuedeck::tr("chave") para texto de UI traduzível (ver Localization.h / docs/i18n.md).
    juce::String(const char*) / fromUTF8(u8"…") podem partir acentos no MSVC. */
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

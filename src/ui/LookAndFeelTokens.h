#pragma once

#include <juce_graphics/juce_graphics.h>

namespace cuedeck::ui::tokens
{
inline const juce::Colour background { 0xff11151b };
inline const juce::Colour panel { 0xff1b222c };
inline const juce::Colour surface { 0xff252e3a };
inline const juce::Colour border { 0xff354152 };
inline const juce::Colour text { 0xffeef2f6 };
inline const juce::Colour textSecondary { 0xffa9b5c4 };
inline const juce::Colour accent { 0xff39bfd0 };
inline const juce::Colour playing { 0xff54c78a };
inline const juce::Colour warning { 0xffe6b45d };
inline const juce::Colour danger { 0xffe36969 };
inline const juce::Colour purple { 0xffa78bfa };
inline const juce::Colour blue { 0xff7aa2f7 };

inline juce::Font uiFont(float size, int style = juce::Font::plain)
{
  return juce::Font(juce::FontOptions("Segoe UI", size, style));
}

inline juce::Colour fromHex(const juce::String& hex)
{
  auto h = hex.trimCharactersAtStart("#");
  if (h.length() == 6)
    return juce::Colour((juce::uint32) (0xff000000 | (juce::uint32) h.getHexValue32()));
  return accent;
}
}

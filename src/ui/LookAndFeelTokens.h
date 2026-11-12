#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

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
class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
  LookAndFeel()
  {
    setColour(juce::ResizableWindow::backgroundColourId, background);
    setColour(juce::PopupMenu::backgroundColourId, panel);
    setColour(juce::PopupMenu::textColourId, text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, surface);
    setColour(juce::PopupMenu::highlightedTextColourId, accent);
    setColour(juce::TextEditor::backgroundColourId, background);
    setColour(juce::TextEditor::textColourId, text);
    setColour(juce::TextEditor::outlineColourId, border);
    setColour(juce::ComboBox::backgroundColourId, surface);
    setColour(juce::ComboBox::textColourId, text);
    setColour(juce::ComboBox::outlineColourId, border);
  }
  juce::Font getTextButtonFont(juce::TextButton&, int) override { return uiFont(13.0f); }
  void drawButtonBackground(juce::Graphics& g, juce::Button& button, const juce::Colour& colour,
                            bool hovered, bool down) override
  {
    auto fill = colour;
    if (hovered) fill = fill.brighter(0.06f);
    if (down) fill = fill.brighter(0.12f);
    g.setColour(fill.withMultipliedAlpha(button.isEnabled() ? 1.0f : 0.35f));
    g.fillRoundedRectangle(button.getLocalBounds().toFloat().reduced(0.5f), 5.0f);
  }
  void drawTextEditorOutline(juce::Graphics& g, int width, int height, juce::TextEditor& editor) override
  {
    if (! editor.isEnabled()) return;
    g.setColour(editor.hasKeyboardFocus(true) ? accent.withAlpha(0.7f) : border.withAlpha(0.55f));
    g.drawRoundedRectangle(0.5f, 0.5f, (float) width - 1.0f, (float) height - 1.0f, 4.0f, 1.0f);
  }
};

}

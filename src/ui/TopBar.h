#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace cuedeck::ui
{
/** Barra superior: marca, projecto, modo, estado, engine e timecode LTC. */
class TopBar final : public juce::Component
{
public:
  TopBar();
  ~TopBar() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  void setProjectName(const juce::String& name);
  void setSaved(bool saved);
  void setEngineInfo(const juce::String& info);
  void setTimecode(const juce::String& timecode);

  /** 0 Preparação, 1 Espetáculo, 2 Ensaio. Os três botões são exclusivos. */
  std::function<void(int)> onModeChanged;

private:
  void styleModeButton(juce::TextButton& button);
  void applyMode(int mode, bool notify);

  juce::Label brandLabel;
  juce::Label projectLabel;
  juce::Label savedLabel;
  juce::Label engineLabel;
  juce::Label conceptPill;
  juce::TextButton preparacaoButton;
  juce::TextButton espetaculoButton;
  juce::TextButton ensaioButton;
  juce::Label timecodeLabel;
  juce::Label timecodeMetaLabel;

  int selectedMode = 0;

  bool isSaved { true };

  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopBar)
};
}

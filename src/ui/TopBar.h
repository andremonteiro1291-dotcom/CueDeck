#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace cuedeck::ui
{
/** Barra superior: marca, projecto, estado, engine e timecode LTC. */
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

private:
  juce::Label brandLabel;
  juce::Label projectLabel;
  juce::Label savedLabel;
  juce::Label engineLabel;
  juce::Label conceptPill;
  juce::Label timecodeLabel;
  juce::Label timecodeMetaLabel;

  bool isSaved { true };

  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopBar)
};
}

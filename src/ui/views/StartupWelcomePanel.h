#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace cuedeck::ui
{
/** Ecrã de arranque: abrir projecto, novo, ou modelo (demo). Cobre a UI até à escolha. */
class StartupWelcomePanel final : public juce::Component
{
public:
  StartupWelcomePanel();
  ~StartupWelcomePanel() override = default;

  std::function<void()> onOpenOtherProject;
  std::function<void(const juce::File&)> onOpenRecent;
  std::function<void()> onNewBlankProject;
  std::function<void()> onOpenTemplate;

  void setRecentProjects(const juce::StringArray& absolutePaths);
  void paint(juce::Graphics& g) override;
  void resized() override;

private:
  static juce::Font segoe(float height, int style = juce::Font::plain);

  juce::Label brandLabel;
  juce::Label titleLabel;
  juce::Label subtitleLabel;
  juce::Label recentCaption;
  juce::ComboBox recentBox;
  juce::TextButton openRecentButton { juce::String::fromUTF8(u8"Abrir recente") };
  juce::TextButton openOtherButton { juce::String::fromUTF8(u8"Abrir outro projecto…") };
  juce::TextButton newBlankButton { juce::String::fromUTF8(u8"Novo projecto") };
  juce::TextButton templateButton { juce::String::fromUTF8(u8"Modelo (demo)") };
  juce::Label footerNote;
  juce::StringArray recentPaths;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StartupWelcomePanel)
};
}

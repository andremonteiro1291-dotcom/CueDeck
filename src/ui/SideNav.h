#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/AppView.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Navegação lateral esquerda com vistas da aplicação. */
class SideNav final : public juce::Component,
                        public juce::TooltipClient
{
public:
  SideNav();
  ~SideNav() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent& event) override;
  void mouseMove(const juce::MouseEvent& event) override;
  void mouseExit(const juce::MouseEvent& event) override;
  juce::String getTooltip() override;

  std::function<void(cuedeck::app::AppView)> onViewChanged;

  void setCurrentView(cuedeck::app::AppView view);
  /** Recarrega rótulos/tooltips após mudança de idioma. */
  void retranslate();

private:
  struct NavItem
  {
    cuedeck::app::AppView view;
    juce::String label;
    juce::Rectangle<int> bounds;
  };

  std::vector<NavItem> items;
  cuedeck::app::AppView currentView { cuedeck::app::AppView::Cues };
  int hoveredIndex { -1 };

  int indexAt(juce::Point<int> pos) const;
  void drawItemIcon(juce::Graphics& g, cuedeck::app::AppView view,
                    juce::Rectangle<float> area, juce::Colour colour) const;

  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SideNav)
};
}

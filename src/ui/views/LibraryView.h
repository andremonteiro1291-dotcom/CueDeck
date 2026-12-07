#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "ui/views/CueLibraryPanel.h"

namespace cuedeck::ui
{
/** Vista dedicada da biblioteca de media (lista, importação e arrastar ficheiros). */
class LibraryView final : public juce::Component
{
public:
  LibraryView();
  ~LibraryView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  CueLibraryPanel panel;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LibraryView)
};
}
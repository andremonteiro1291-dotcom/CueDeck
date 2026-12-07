#include "ui/views/LibraryView.h"

#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
LibraryView::LibraryView()
{
  addAndMakeVisible(panel);
}

void LibraryView::paint(juce::Graphics& g)
{
  g.fillAll(tokens::background);
}

void LibraryView::resized()
{
  panel.setBounds(getLocalBounds());
}
}
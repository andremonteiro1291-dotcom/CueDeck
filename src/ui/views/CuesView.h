#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "persistence/ProjectStore.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Lista tabular de cues — só selecção (sem disparo). */
class CuesView final : public juce::Component,
                       private juce::ListBoxModel
{
public:
  CuesView();
  ~CuesView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  /** Actualiza cues, índice seleccionado e vozes activas (estado A REPRODUZIR). */
  void refresh(const std::vector<cuedeck::persistence::CueDefinition>& cues,
               int selectedIndex,
               const std::vector<cuedeck::audio::VoiceSnapshot>& voices);

  std::function<void(int)> onCueSelected;

private:
  int getNumRows() override;
  void paintListBoxItem(int rowNumber,
                        juce::Graphics& g,
                        int width,
                        int height,
                        bool rowIsSelected) override;
  void listBoxItemClicked(int row, const juce::MouseEvent&) override;
  void selectedRowsChanged(int lastRowSelected) override;

  struct ColumnLayout
  {
    int numX = 0, numW = 48;
    int nameX = 0, nameW = 180;
    int stateX = 0, stateW = 170;
    int durX = 0, durW = 78;
    int outX = 0, outW = 72;
  };

  ColumnLayout layoutColumns(int width) const;
  void paintHeader(juce::Graphics& g, juce::Rectangle<int> area) const;
  static juce::String formatDuration(double sec);
  static juce::String outputLabelFor(const cuedeck::persistence::CueDefinition& cue);
  const cuedeck::audio::VoiceSnapshot* findVoiceForCue(const juce::String& cueName) const;

  juce::Label titleLabel;
  juce::ListBox list { "CuesView", this };

  std::vector<cuedeck::persistence::CueDefinition> cues;
  std::vector<cuedeck::audio::VoiceSnapshot> voices;
  int selectedIndex = -1;
  bool suppressCallback = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CuesView)
};
}

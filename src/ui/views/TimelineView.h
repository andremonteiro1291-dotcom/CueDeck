#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace cuedeck::ui
{
/** Timeline multi-pista simplificada com clips coloridos e playhead. */
class TimelineView final : public juce::Component
{
public:
  TimelineView();
  ~TimelineView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  /** Actualiza a posição do playhead (segundos desde o início). */
  void refresh(double timeSec);

  double getPlayheadSec() const noexcept { return playheadSec; }

private:
  struct ClipBlock
  {
    juce::String name;
    double startSec { 0.0 };
    double durationSec { 1.0 };
    bool crossfadeWithNext { false };
  };

  struct Track
  {
    juce::String name;
    juce::String routeLabel;
    juce::Colour accent;
    bool muted { false };
    float level { 0.75f };
    std::vector<ClipBlock> clips;
  };

  std::vector<Track> tracks;
  double playheadSec { 0.0 };
  double visibleDurationSec { 150.0 };

  juce::Rectangle<int> toolsBounds;
  juce::Rectangle<int> rulerBounds;
  juce::Rectangle<int> tracksBounds;
  juce::Rectangle<int> editorBounds;
  int headerWidth { 168 };

  void buildDemoTracks();
  float timeToX(double sec, juce::Rectangle<int> lane) const;
  void paintTools(juce::Graphics& g) const;
  void paintRuler(juce::Graphics& g) const;
  void paintTracks(juce::Graphics& g) const;
  void paintEditor(juce::Graphics& g) const;
  void paintWaveformStub(juce::Graphics& g, juce::Rectangle<float> area,
                         juce::Colour colour) const;
  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimelineView)
};
}

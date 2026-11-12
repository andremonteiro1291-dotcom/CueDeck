#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "media/EditDocument.h"

namespace cuedeck::ui
{
/** Timeline multi-pista alimentada por EditDocument (edição não destrutiva). */
class TimelineView final : public juce::Component
{
public:
  TimelineView();
  ~TimelineView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent& e) override;

  /** Actualiza a posição do playhead (segundos desde o início). */
  void refresh(double timeSec);

  double getPlayheadSec() const noexcept { return playheadSec; }
  const cuedeck::media::EditDocument& getDocument() const noexcept { return document; }

private:
  cuedeck::media::EditDocument document;
  double playheadSec { 0.0 };
  double visibleDurationSec { 60.0 };
  juce::String selectedClipId;
  int selectedTool { 0 };

  juce::Rectangle<int> toolsBounds;
  juce::Rectangle<int> rulerBounds;
  juce::Rectangle<int> tracksBounds;
  juce::Rectangle<int> editorBounds;
  int headerWidth { 168 };

  void loadFromDocument();
  float timeToX(double sec, juce::Rectangle<int> lane) const;
  juce::String formatTimecode(double sec) const;
  const cuedeck::media::ClipRegion* selectedClip() const noexcept;

  void paintTools(juce::Graphics& g) const;
  void paintRuler(juce::Graphics& g) const;
  void paintTracks(juce::Graphics& g) const;
  void paintEditor(juce::Graphics& g) const;
  void paintWaveformStub(juce::Graphics& g, juce::Rectangle<float> area,
                         juce::Colour colour) const;
  void paintFadeHints(juce::Graphics& g, juce::Rectangle<float> clipR,
                      const cuedeck::media::ClipRegion& clip,
                      juce::Colour accent) const;

  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TimelineView)
};
}

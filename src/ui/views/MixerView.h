#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "persistence/ProjectStore.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Mixer de masters: strips horizontais com fader, medidores, Mute/Solo. */
class MixerView final : public juce::Component
{
public:
  MixerView();
  ~MixerView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  std::function<void(const juce::String& busId, double gainDb)> onGain;
  std::function<void(const juce::String& busId, bool muted)> onMute;
  std::function<void(const juce::String& busId, bool solo)> onSolo;

  void refresh(const std::vector<cuedeck::persistence::BusDefinition>& buses,
               const std::vector<cuedeck::audio::BusMeter>& meters);
  /** Em Espetáculo: faders/mute/solo ao vivo sem marcar o projecto sujo. */
  void setLiveShowHint(bool liveShow);

private:
  class ChannelStrip final : public juce::Component
  {
  public:
    explicit ChannelStrip(MixerView& owner);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void apply(const cuedeck::persistence::BusDefinition& bus,
               float peakLLinear,
               float peakRLinear);

    juce::String busId;
    juce::Colour accent { 0xff54c78a };

  private:
    MixerView& owner;
    juce::Label nameLabel;
    juce::Label vstBadge;
    juce::Label deviceLabel;
    juce::Label gainLabel;
    juce::Slider fader;
    juce::TextButton muteButton { "M" };
    juce::TextButton soloButton { "S" };

    float peakL { 0.0f };
    float peakR { 0.0f };
    bool muted { false };
    bool solo { false };
    bool updating { false };

    void styleToggle(juce::TextButton& button, bool active, juce::Colour activeColour);
    static float linearToMeterNorm(float peakLinear);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStrip)
  };

  juce::Label titleLabel;
  juce::Label clockNote;
  juce::Label pluginNote;
  juce::Label liveShowNote;
  juce::OwnedArray<ChannelStrip> strips;

  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerView)
};
}

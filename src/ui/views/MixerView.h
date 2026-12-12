#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "persistence/ProjectStore.h"
#include "plugins/PluginCatalog.h"
#include "ui/views/FxRackPanel.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Mixer: gains/mute/solo + único painel de configuração VST3 (FxRackPanel). */
class MixerView final : public juce::Component
{
public:
  MixerView();
  ~MixerView() override;

  void paint(juce::Graphics& g) override;
  void resized() override;

  std::function<void(const juce::String& busId, double gainDb)> onGain;
  std::function<void(const juce::String& busId, bool muted)> onMute;
  std::function<void(const juce::String& busId, bool solo)> onSolo;
  std::function<void(const juce::String& busId, bool enabled, double ceilingDb)> onLimiterChanged;
  std::function<void(const juce::String& busId)> onResetLoudness;

  std::function<void(const juce::String& busId, const juce::String& path, const juce::String& name)> onAddEffect;
  std::function<void(const juce::String& busId, int effectIndex)> onRemoveEffect;
  std::function<void(const juce::String& busId, int effectIndex)> onOpenEffect;
  std::function<void(const juce::String& busId, int effectIndex, bool enabled)> onBypassEffect;
  std::function<void(const juce::String& busId, int effectIndex, int delta)> onMoveEffect;

  void refresh(const std::vector<cuedeck::persistence::BusDefinition>& buses,
               const std::vector<cuedeck::audio::BusMeter>& meters);
  /** Em Espetáculo: faders/mute/solo ao vivo sem marcar o projecto sujo. */
  void setLiveShowHint(bool liveShow);
  /** Em Espetáculo: bloqueia adicionar/remover efeitos; abrir editor pode permanecer. */
  void setEffectsLocked(bool locked);
  /** Repõe o painel FX dentro do mixer (útil se a janela destacada falhar). */
  void restoreFxPanelLayout();
  bool isFxPanelFloating() const noexcept { return fxFloating; }

private:
  class ChannelStrip final : public juce::Component
  {
  public:
    explicit ChannelStrip(MixerView& owner);

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;

    void apply(const cuedeck::persistence::BusDefinition& bus,
               const cuedeck::audio::BusMeter& meter);
    void setSelected(bool shouldBeSelected);

    juce::String busId;
    juce::Colour accent { 0xff54c78a };

  private:
    MixerView& owner;
    juce::Label nameLabel;
    juce::Label deviceLabel;
    juce::Label fxCountLabel;
    juce::Label loudnessLabel;
    juce::Label gainLabel;
    juce::Slider fader;
    juce::TextButton muteButton { "M" };
    juce::TextButton soloButton { "S" };
    juce::TextButton fxButton { "FX" };
    juce::ToggleButton limiterToggle { "LIM" };
    juce::TextButton resetLufsButton { "RST" };

    float peakL { 0.0f };
    float peakR { 0.0f };
    bool muted { false };
    bool solo { false };
    bool selected { false };
    bool updating { false };

    void styleToggle(juce::TextButton& button, bool active, juce::Colour activeColour);
    static float linearToMeterNorm(float peakLinear);
    static juce::String formatChainLabel(const cuedeck::persistence::BusDefinition& bus);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChannelStrip)
  };

  class FxFloatWindow final : public juce::DocumentWindow
  {
  public:
    FxFloatWindow(MixerView& owner);
    void closeButtonPressed() override;
  private:
    MixerView& owner;
  };

  void selectBus(const juce::String& busId);
  void refreshFxPanel();
  void wireFxPanelCallbacks();
  void toggleFxFloat();
  void dockFxPanel();
  void floatFxPanel();
  int selectedBusIndex() const;

  juce::Label titleLabel;
  juce::Label clockNote;
  juce::Label liveShowNote;
  juce::OwnedArray<ChannelStrip> strips;

  cuedeck::plugins::PluginCatalog pluginCatalog;
  FxRackPanel fxPanel;
  std::unique_ptr<FxFloatWindow> fxFloatWindow;
  juce::Label fxDockPlaceholder;
  juce::TextButton fxDockButton { "Acoplar" };

  std::vector<cuedeck::persistence::BusDefinition> outputBuses;
  juce::String selectedBusId;
  bool effectsLocked { false };
  bool fxFloating { false };

  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MixerView)
};
}

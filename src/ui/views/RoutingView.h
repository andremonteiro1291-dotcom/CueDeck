#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "persistence/ProjectStore.h"

#include <vector>

namespace cuedeck::ui
{
/** Tabela bus → dispositivo → canais, com aviso de validação sem fallback silencioso. */
class RoutingView final : public juce::Component,
                          public juce::TooltipClient
{
public:
  RoutingView();
  ~RoutingView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;
  juce::String getTooltip() override;

  void refresh(const std::vector<cuedeck::persistence::BusDefinition>& buses,
               const std::vector<cuedeck::persistence::RoutingEntry>& routing);
  /** Em Espetáculo: routing só de leitura (alterações em Configurações bloqueadas). */
  void setShowLockedHint(bool locked);
  void setDevices(const juce::StringArray& devices);
  std::function<void(const juce::String&, const juce::String&, const juce::String&,
                     const juce::String&, int, int)> onApplyOutput;

private:
  void loadSelectedOutput();
  juce::ComboBox busBox, endpointBox, deviceBox;
  juce::TextEditor nameEditor;
  juce::Slider leftChannel, rightChannel;
  juce::TextButton applyButton { "Aplicar saída" };
  std::vector<cuedeck::persistence::BusDefinition> outputBuses;
  std::vector<cuedeck::persistence::RoutingEntry> outputRoutes;
  juce::String outputSignature;
  juce::StringArray deviceNames;
  bool showLocked = false;
  struct Row
  {
    juce::String busId;
    juce::String busName;
    juce::String deviceLabel;
    juce::String channelsText;
    bool valid { true };
    juce::Rectangle<int> bounds;
  };

  juce::Label titleLabel;
  juce::Label noteLabel;
  juce::Label lockedNote;
  std::vector<Row> rows;
  juce::Rectangle<int> tableBounds;

  juce::String busNameFor(const juce::String& busId,
                          const std::vector<cuedeck::persistence::BusDefinition>& buses) const;
  static juce::String formatChannels(const std::vector<int>& channels);
  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoutingView)
};
}

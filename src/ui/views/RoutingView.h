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

private:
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

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/Utf8.h"
#include "persistence/ProjectStore.h"

#include <vector>

namespace cuedeck::ui
{
/** Único sítio do patch host: master bus → device slot → physical channels.
    Dispositivos em Configurações → Áudio; inserts VST3 no Mixer.
    Not VST3 IComponent::getRoutingInfo — that is inside each hosted processor. */
class RoutingView final : public juce::Component,
                          public juce::TooltipClient
{
public:
  struct SlotHardwareInfo
  {
    juce::String id;
    juce::String deviceName;
    bool open = false;
    bool isMaster = false;
    int channelCount = 0;
    juce::StringArray channelNames;
  };

  RoutingView();
  ~RoutingView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;
  void mouseDown(const juce::MouseEvent& e) override;
  juce::String getTooltip() override;

  void refresh(const std::vector<cuedeck::persistence::BusDefinition>& buses,
               const std::vector<cuedeck::persistence::RoutingEntry>& routing);
  /** Em Espetáculo: routing só de leitura (alterações em Configurações bloqueadas). */
  void setShowLockedHint(bool locked);
  void setDevices(const juce::StringArray& devices);
  /** Estado do hardware aberto por slot (até 4). */
  void setSlotHardware(const std::vector<SlotHardwareInfo>& slots);
  /** Embebido em Configurações → Áudio (sem título duplicado). */
  void setEmbeddedInSettings(bool embedded);
  int preferredContentHeight() const;
  std::function<void(const juce::String&, const juce::String&, const juce::String&,
                     const juce::String&, int, int)> onApplyOutput;

private:
  void loadSelectedOutput();
  void updateEndpointDependentUi();
  void updateChannelLimits();
  void rebuildEndpointBox();
  juce::String endpointLabelFor(const juce::String& endpointId) const;
  /** Nome legível do dispositivo do slot — nunca o id interno (dev.slot.N). */
  juce::String displayNameForSlot(const SlotHardwareInfo& slot) const;
  juce::String deviceNameFromRouting(const juce::String& endpointId) const;
  const SlotHardwareInfo* slotForEndpoint(const juce::String& endpointId) const;
  const SlotHardwareInfo* selectedSlot() const;

  juce::ComboBox busBox, endpointBox, deviceBox;
  juce::TextEditor nameEditor;
  juce::Slider leftChannel, rightChannel;
  juce::TextButton applyButton { cuedeck::u8s(u8"Aplicar saída") };
  juce::Label busFieldLabel, nameFieldLabel, endpointFieldLabel, deviceFieldLabel;
  juce::Label leftFieldLabel, rightFieldLabel;
  juce::Label hardwareInfoLabel;
  juce::Label clockWarningLabel;

  std::vector<cuedeck::persistence::BusDefinition> outputBuses;
  std::vector<cuedeck::persistence::RoutingEntry> outputRoutes;
  juce::String outputSignature;
  juce::StringArray deviceNames;
  std::vector<SlotHardwareInfo> slotHardware;
  bool secondaryDeviceOpen { false };
  bool showLocked = false;
  bool embeddedInSettings { false };

  struct Row
  {
    juce::String busId;
    juce::String busName;
    juce::String endpointLabel;
    juce::String deviceLabel;
    juce::String channelsText;
    bool valid { true };
    bool usesSatellite { false };
    juce::Rectangle<int> bounds;
  };

  juce::Label titleLabel;
  juce::Label noteLabel;
  juce::Label lockedNote;
  std::vector<Row> rows;
  juce::Rectangle<int> tableBounds;

  juce::String busNameFor(const juce::String& busId,
                          const std::vector<cuedeck::persistence::BusDefinition>& buses) const;
  /** CLICK/PREVIEW por id ou role — não podem usar o endpoint WASAPI por omissão do PA. */
  static bool isProtectedMonitorBus(const juce::String& busId,
                                    const std::vector<cuedeck::persistence::BusDefinition>& buses);
  static juce::String formatChannels(const std::vector<int>& channels);
  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoutingView)
};
}

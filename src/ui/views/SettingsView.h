#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/Utf8.h"

#include <functional>

namespace cuedeck::ui
{
/** Configurações: secções Geral/Áudio, dispositivos, sync LTC e Aplicar/Cancelar. */
class SettingsView final : public juce::Component
{
public:
  SettingsView();
  ~SettingsView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  std::function<void(int sampleRate, int bufferSize)> onApply;
  std::function<void()> onCancel;

  void refresh(int sampleRate, int bufferSize, const juce::StringArray& deviceNames);
  void setSyncLocked(bool locked);

  int getDraftSampleRate() const;
  int getDraftBufferSize() const;
  juce::String getSelectedDeviceName() const;

private:
  enum class Section
  {
    Geral,
    Audio
  };

  Section section { Section::Audio };
  bool syncLocked { true };
  juce::StringArray devices;

  juce::Label titleLabel;
  juce::TextButton geralButton { "Geral" };
  juce::TextButton audioButton { cuedeck::u8s(u8"Áudio") };

  juce::Label sampleRateCaption;
  juce::ComboBox sampleRateBox;
  juce::Label bufferCaption;
  juce::ComboBox bufferBox;
  juce::Label devicesCaption;
  juce::ListBox deviceList { "Dispositivos" };
  juce::Label clockNote;

  juce::Label syncCaption;
  juce::Label syncSourceCaption;
  juce::ComboBox syncSourceBox;
  juce::Label frameRateCaption;
  juce::ComboBox frameRateBox;
  juce::Label lockStatusLabel;

  juce::TextButton cancelButton { "Cancelar" };
  juce::TextButton applyButton { "Aplicar" };

  class DeviceListModel final : public juce::ListBoxModel
  {
  public:
    explicit DeviceListModel(SettingsView& owner) : owner(owner) {}
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g,
                          int width, int height, bool rowIsSelected) override;

  private:
    SettingsView& owner;
  };

  DeviceListModel deviceModel { *this };
  juce::Rectangle<int> navBounds;
  juce::Rectangle<int> contentBounds;
  juce::Rectangle<int> syncBounds;

  void selectSection(Section next);
  void updateSectionVisibility();
  void styleNavButton(juce::TextButton& button, bool active);
  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsView)
};
}

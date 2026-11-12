#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "persistence/ProjectStore.h"

#include <functional>
#include <optional>

namespace cuedeck::ui
{
/** Painel de detalhe do cue seleccionado: nome, waveform sintética, ganho, fade e saída. */
class CueInspector final : public juce::Component,
                             public juce::FileDragAndDropTarget
{
public:
  CueInspector();
  ~CueInspector() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;
  bool isInterestedInFileDrag(const juce::StringArray& files) override;
  void filesDropped(const juce::StringArray& files, int x, int y) override;

  /** Actualiza o inspector; nullptr limpa o painel. */
  void setCue(const cuedeck::persistence::CueDefinition* cue);

  /** Opções do combo de saída (ex.: PA, PALCO). Se vazio, usa predefinições. */
  void setOutputOptions(const juce::StringArray& options);

  std::function<void(const juce::String& cueId, const juce::String& newName)> onNameChanged;
  std::function<void(const juce::String& cueId, double gainDb, double fadeSec)> onGainFadeChanged;
  std::function<void(const juce::String& cueId, const juce::String& busId)> onOutputChanged;
  std::function<void(const juce::File& file)> onFileDropped;

private:
  class WaveformPanel final : public juce::Component
  {
  public:
    void setDuration(double sec);
    void paint(juce::Graphics& g) override;

  private:
    double durationSec = 30.0;
  };

  void emitGainFade();
  void commitCueName();
  void syncControlsFromCue();
  static juce::String formatDuration(double sec);
  static juce::String busIdToLabel(const juce::String& busId);

  juce::Label headerLabel;
  juce::Label nameLabel;
  juce::TextEditor nameEditor;
  juce::Label cueMetaLabel;
  juce::Label mediaLabel;
  WaveformPanel waveform;
  juce::Label gainLabel;
  juce::Slider gainSlider;
  juce::Label gainValueLabel;
  juce::Label fadeLabel;
  juce::Slider fadeSlider;
  juce::Label fadeValueLabel;
  juce::Label outputLabel;
  juce::ComboBox outputCombo;

  std::optional<cuedeck::persistence::CueDefinition> current;
  bool suppressNotify = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CueInspector)
};
}

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "persistence/ProjectStore.h"

#include <functional>
#include <optional>
#include <vector>

namespace cuedeck::ui
{
/** Painel de detalhe do cue seleccionado: nome, waveform, região, fades, loop, ganho, saída e envios. */
class CueInspector final : public juce::Component,
                             public juce::FileDragAndDropTarget
{
public:
  CueInspector();
  ~CueInspector() override;

  void paint(juce::Graphics& g) override;
  void resized() override;
  bool isInterestedInFileDrag(const juce::StringArray& files) override;
  void filesDropped(const juce::StringArray& files, int x, int y) override;

  /** Actualiza o inspector; nullptr limpa o painel. */
  void setCue(const cuedeck::persistence::CueDefinition* cue);

  /** Opções do combo de saída (ex.: PA, PALCO). Se vazio, usa predefinições. */
  void setOutputOptions(const juce::StringArray& options);

  /**
   * Altura mínima para mostrar o inspector sem cortar controlos.
   * A vista de cues mete o painel num viewport.
   */
  int preferredContentHeight() const;

  std::function<void(const juce::String& cueId, const juce::String& newName)> onNameChanged;
  std::function<void(const juce::String& cueId, double gainDb, double fadeSec)> onGainFadeChanged;
  std::function<void(const juce::String& cueId, const juce::String& busId)> onOutputChanged;
  std::function<void(const juce::File& file)> onFileDropped;

  /** Região de reprodução. endSec 0 = até ao fim.
      transition: Manual, AutoContinue ou AutoFollow. */
  std::function<void(const juce::String& cueId,
                     double startSec,
                     double endSec,
                     double fadeInSec,
                     double fadeOutSec,
                     bool loop,
                     const juce::String& transition)> onRegionChanged;

private:
  /** Picos reais do ficheiro da cue. A leitura corre fora da thread de mensagens. */
  class WaveformPanel final : public juce::Component,
                              private juce::Thread
  {
  public:
    WaveformPanel();
    ~WaveformPanel() override;

    /**
     * hasCue false limpa o painel.
     * Ficheiro ausente ou ilegível mostra «ficheiro em falta», sem onda sintética.
     * startSec/endSec marcam a região; endSec 0 é até ao fim.
     */
    void setMedia(const juce::String& mediaPath, double startSec, double endSec, bool hasCue);

    void paint(juce::Graphics& g) override;

  private:
    void run() override;

    juce::CriticalSection lock;
    juce::WaitableEvent workAvailable;

    juce::String requestedPath;
    int requestId = 0;

    std::vector<float> peakMin;
    std::vector<float> peakMax;
    double fileDurationSec = 0.0;
    double startSec = 0.0;
    double endSec = 0.0;
    bool active = false;
    bool missing = false;
    bool loading = false;
    juce::String loadedPath;
  };

  /** Commit síncrono. O onFocusLost do TextEditor é uma mensagem e o
      refresh a 15 Hz reporia o texto antes de gravar. */
  class SecondsField final : public juce::TextEditor
  {
  public:
    std::function<void()> onCommit;
    void focusLost(juce::Component::FocusChangeType cause) override;
    bool keyPressed(const juce::KeyPress& key) override;
  };

  void emitGainFade();
  void emitRegion();
  void commitCueName();
  void syncControlsFromCue(bool keepStartText = false, bool keepEndText = false);
  void showTransition(const juce::String& key);
  juce::String transitionKey() const;
  bool dragInProgress() const;
  static juce::String formatDuration(double sec);
  static juce::String busIdToLabel(const juce::String& busId);

  juce::Label headerLabel;
  juce::Label nameLabel;
  juce::TextEditor nameEditor;
  juce::Label cueMetaLabel;
  juce::Label mediaLabel;
  WaveformPanel waveform;
  juce::Label regionLabel;
  juce::Label startLabel;
  SecondsField startEditor;
  juce::Label endLabel;
  SecondsField endEditor;
  juce::Label endHintLabel;
  juce::Label fadeInLabel;
  juce::Slider fadeInSlider;
  juce::Label fadeInValueLabel;
  juce::Label fadeLabel;
  juce::Slider fadeSlider;
  juce::Label fadeValueLabel;
  juce::ToggleButton loopToggle { "Loop" };
  juce::Label transitionLabel;
  juce::ComboBox transitionCombo;
  juce::Label gainLabel;
  juce::Slider gainSlider;
  juce::Label gainValueLabel;
  juce::Label outputLabel;
  juce::ComboBox outputCombo;
  juce::Label sendsLabel;

  std::optional<cuedeck::persistence::CueDefinition> current;
  bool suppressNotify = false;
  bool sliderHeld = false;
  bool emittingRegion = false;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CueInspector)
};
}

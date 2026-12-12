#pragma once

#include "audio/AudioEditModel.h"
#include "persistence/ProjectStore.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>
#include <vector>

namespace cuedeck::ui
{
/** Janela de edição de áudio por cue (fase 2 — UI mínima + operações sobre o modelo). */
class AudioEditWindow final : public juce::DocumentWindow
{
public:
  AudioEditWindow();
  ~AudioEditWindow() override;

  void openForCue(const cuedeck::persistence::CueDefinition& cue,
                  const juce::File& mediaFile);
  void closeWindow();

  std::function<void(const juce::String& cueId, const cuedeck::audio::AudioEditDocument& doc)> onApply;
  std::function<void()> onCancelled;

private:
  class Content final : public juce::Component
  {
  public:
    Content();
    void resized() override;
    void paint(juce::Graphics& g) override;

    void load(const cuedeck::persistence::CueDefinition& cue, const juce::File& mediaFile);
    cuedeck::audio::AudioEditDocument currentDoc() const { return doc; }
    juce::String cueId() const { return cueIdValue; }
    bool isDirty() const noexcept { return dirty; }

    std::function<void()> onApplyClicked;
    std::function<void()> onCancelClicked;
    std::function<void()> onExportClicked;

  private:
    void pushUndo();
    void updateSelectionLabels();
    void applyOp(bool (*op)(cuedeck::audio::AudioEditDocument&, int64_t, int64_t));
    void applyGainMinus6();

    juce::String cueIdValue;
    juce::File media;
    cuedeck::audio::AudioEditDocument doc;
    std::vector<cuedeck::audio::AudioEditDocument> undoStack;
    bool dirty = false;

    int64_t selStart = 0;
    int64_t selEnd = 0;

    juce::Label titleLabel;
    juce::Label selectionLabel;
    juce::Label waveformPlaceholder;
    juce::TextButton removeBtn, silenceBtn, keepBtn, gainBtn;
    juce::TextButton undoBtn, applyBtn, cancelBtn, exportBtn;
  };

  void closeButtonPressed() override;

  Content content;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEditWindow)
};
}

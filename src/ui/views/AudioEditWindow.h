#pragma once

#include "audio/AudioEditModel.h"
#include "persistence/ProjectStore.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <functional>
#include <optional>
#include <vector>

namespace cuedeck::ui
{
/**
 * Janela de edição de áudio por cue.
 * Técnica de região: handles início/fim arrastáveis (padrão SonoBus / sample editors MIT),
 * com hit-test nas margens; seek bar independente da selecção.
 */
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
  class WaveformCanvas final : public juce::Component, private juce::Thread
  {
  public:
    WaveformCanvas();
    ~WaveformCanvas() override;

    void setMedia(const juce::File& file);
    void setSelection(int64_t start, int64_t end, int sampleRate, int64_t totalSamples);
    void setPlayheadSample(int64_t sample);
    std::function<void(int64_t, int64_t)> onSelectionChanged;

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

  private:
    enum class DragMode { none, create, moveStart, moveEnd };

    void run() override;
    int64_t sampleAtX(float x) const;
    float xAtSample(int64_t s) const;
    DragMode hitTestEdge(float x) const;
    void notifySelection();

    juce::File mediaFile;
    std::vector<float> mins, maxs;
    int sampleRate = 48000;
    int64_t totalSamples = 0;
    int64_t selStart = 0, selEnd = 0;
    int64_t viewStart = 0, viewEnd = 0;
    int64_t playheadSample = -1;
    int64_t dragAnchor = 0;
    DragMode dragMode = DragMode::none;
    float zoom = 1.0f;
    std::atomic<int> generation { 0 };
    juce::CriticalSection lock;

    static constexpr float kHandleHitPx = 10.0f;
  };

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
    void syncSeekFromPlayhead(bool notify);
    void applyOp(bool (*op)(cuedeck::audio::AudioEditDocument&, int64_t, int64_t));
    void applyGainMinus6();

    juce::String cueIdValue;
    juce::File media;
    cuedeck::audio::AudioEditDocument doc;
    std::vector<cuedeck::audio::AudioEditDocument> undoStack;
    bool dirty = false;
    bool suppressSeek = false;

    int64_t selStart = 0;
    int64_t selEnd = 0;

    juce::Label titleLabel;
    juce::Label selectionLabel;
    juce::Label seekLabel;
    WaveformCanvas waveform;
    juce::Slider seekSlider;
    juce::TextButton removeBtn, silenceBtn, keepBtn, gainBtn;
    juce::TextButton undoBtn, applyBtn, cancelBtn, exportBtn;
  };

  void closeButtonPressed() override;

  Content content;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioEditWindow)
};
}

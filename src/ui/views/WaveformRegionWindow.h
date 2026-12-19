#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <atomic>
#include <functional>
#include <vector>

namespace cuedeck::ui
{
/**
 * Janela maior do espectro (modelo QLab):
 * handles IN/OUT, seek, zoom com roda, enquadrar, OK/Cancelar.
 * Onda: envelope min/max por pixel a partir do ficheiro (docs/waveform-drawing-research.md).
 */
class WaveformRegionWindow final : public juce::DocumentWindow
{
public:
  WaveformRegionWindow();
  ~WaveformRegionWindow() override;

  void open(const juce::String& title,
            const juce::File& mediaFile,
            double startSec,
            double endSec);

  std::function<void(double startSec, double endSec)> onAccepted;
  std::function<void()> onCancelled;

private:
  class Canvas final : public juce::Component, private juce::Thread
  {
  public:
    Canvas();
    ~Canvas() override;

    void setMedia(const juce::File& file);
    void setRegion(double startSec, double endSec);
    void setPlayheadSec(double sec);
    void zoomToFit();
    void getRegion(double& startSec, double& endSec) const;
    double getDurationSec() const;

    std::function<void()> onRegionChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

  private:
    enum class DragKind { none, start, end };

    void run() override;
    void scheduleEnvelopeRebuild();
    juce::Rectangle<float> waveBounds() const;
    double secondsAtX(float x) const;
    float xAtSeconds(double sec) const;
    DragKind hitTest(float x) const;
    void notify();

    juce::File mediaFile;
    double sampleRate = 48000.0;
    int64_t lengthInSamples = 0;
    double fileDurationSec = 0.0;
    double viewStartSec = 0.0;
    double viewEndSec = 1.0;
    double startSec = 0.0;
    double endSec = 0.0;
    double playheadSec = 0.0;

    /** Envelope da vista actual: 1 min/max por coluna de pixel. */
    std::vector<float> colMin, colMax;
    int envelopeWidth = 0;
    double envelopeViewStart = 0.0;
    double envelopeViewEnd = 0.0;
    bool envelopeReady = false;
    bool envelopeLoading = false;
    /** Zoom extremo: amostras para polyline (x normalizado 0..1 na vista). */
    bool usePolyline = false;
    std::vector<float> polyY; // -1..1, um valor por amostra visível (subamostrada)

    DragKind drag = DragKind::none;
    std::atomic<int> generation { 0 };
    juce::CriticalSection lock;
  };

  class Content final : public juce::Component
  {
  public:
    Content();
    void resized() override;
    void paint(juce::Graphics& g) override;
    void load(const juce::File& file, double startSec, double endSec);
    void getRegion(double& startSec, double& endSec) const;

    std::function<void()> onOk;
    std::function<void()> onCancel;

  private:
    void syncLabels();
    void syncSeek(bool fromSlider);

    Canvas canvas;
    juce::Label titleHint;
    juce::Label inOutLabel;
    juce::Label seekLabel;
    juce::Slider seekSlider;
    juce::TextButton fitBtn, okBtn, cancelBtn;
    bool suppressSeek = false;
  };

  void closeButtonPressed() override;

  Content content;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformRegionWindow)
};
}

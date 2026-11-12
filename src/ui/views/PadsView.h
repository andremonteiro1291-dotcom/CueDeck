#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "cues/PadBank.h"

#include <functional>
#include <vector>

namespace cuedeck::ui
{
/** Grelha 4×3 de pads + painel «Em reprodução». */
class PadsView final : public juce::Component
{
public:
  PadsView();
  ~PadsView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  /**
   * Actualiza pads da página actual, separadores de página e vozes activas.
   * @param highlightedPadNumber número do pad destacado (borda accent); -1 = nenhum.
   */
  void refresh(const std::vector<cuedeck::cues::PadDefinition>& pagePads,
               int currentPage,
               int pageCount,
               const std::vector<cuedeck::audio::VoiceSnapshot>& voices,
               int highlightedPadNumber = -1);

  /** Atalho: lê pads da página actual do PadBank. */
  void refresh(const cuedeck::cues::PadBank& bank,
               const std::vector<cuedeck::audio::VoiceSnapshot>& voices,
               int highlightedPadNumber = -1);
  /** Em Espetáculo: disparo OK; atribuição de media continua bloqueada. */
  void setShowLiveHint(bool liveShow);

  std::function<void(const cuedeck::cues::PadDefinition&)> onPadTriggered;
  std::function<void(int pageIndex)> onPageChanged;

private:
  class PadCell final : public juce::Component,
                        public juce::TooltipClient
  {
  public:
    void setPad(const cuedeck::cues::PadDefinition& def,
                bool playing,
                float progress,
                bool highlighted);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;
    juce::String getTooltip() override;

    std::function<void()> onTriggered;

  private:
    cuedeck::cues::PadDefinition pad;
    bool isPlaying = false;
    float playProgress = 0.0f;
    bool isHighlighted = false;
    bool hasPad = false;
  };

public:
  class NowPlayingPanel final : public juce::Component
  {
  public:
    void setVoices(const std::vector<cuedeck::audio::VoiceSnapshot>& v);
    void paint(juce::Graphics& g) override;

  private:
    std::vector<cuedeck::audio::VoiceSnapshot> voices;
    static juce::String formatTime(double sec);
  };

private:
  void rebuildPageTabs(int pageCount, int currentPage);
  void layoutPadGrid(juce::Rectangle<int> area);
  const cuedeck::audio::VoiceSnapshot* findVoiceForPad(const juce::String& name) const;
  static juce::String formatDuration(double sec);

  juce::Label titleLabel;
  juce::OwnedArray<juce::TextButton> pageTabs;
  juce::Label padsHelpLabel;

  static constexpr int kCols = 4;
  static constexpr int kRows = 3;
  static constexpr int kPadCount = kCols * kRows;
  PadCell pads[kPadCount];

  NowPlayingPanel nowPlaying;
  juce::Label nowPlayingHeader;

  std::vector<cuedeck::cues::PadDefinition> pagePads;
  std::vector<cuedeck::audio::VoiceSnapshot> voices;
  int currentPage = 0;
  int highlightedPad = -1;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadsView)
};
}

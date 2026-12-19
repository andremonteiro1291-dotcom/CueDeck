#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "audio/AudioEngine.h"
#include "cues/PadBank.h"

#include <functional>
#include <optional>
#include <vector>

namespace cuedeck::ui
{
/** Grelha 3×3 de pads + painel «Em reprodução» + meia-aba de configuração. */
class PadsView final : public juce::Component
{
public:
  PadsView();
  ~PadsView() override;

  void paint(juce::Graphics& g) override;
  void paintOverChildren(juce::Graphics& g) override;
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

  /** Pad seleccionado para a meia-aba (0 = nenhum). */
  int selectedPadNumber() const noexcept { return configPadNumber; }
  void selectPadForConfig(int padNumber);

  std::function<void(const cuedeck::cues::PadDefinition&)> onPadTriggered;
  /** Soltar (modo WhileHeld). */
  std::function<void(const cuedeck::cues::PadDefinition&)> onPadReleased;
  std::function<void(int pageIndex)> onPageChanged;

  /** Atribuir caminho relativo da biblioteca ao pad. */
  std::function<void(int padNumber, const juce::String& relativePath)> onAssignLibraryPath;
  std::function<void(int padNumber)> onImportFileForPad;
  std::function<void(int padNumber)> onClearPadMedia;
  std::function<void(int padNumber, cuedeck::cues::PadMode mode)> onPadModeChanged;
  std::function<void(int padNumber, bool loop)> onPadLoopChanged;
  std::function<void(int padNumber, const juce::String& name)> onPadNameChanged;
  std::function<void(int padNumber, double gainDb)> onPadGainChanged;
  /** Pedido: atribuir o item seleccionado na biblioteca global a este pad. */
  std::function<void(int padNumber)> onRequestAssignFromLibrarySelection;

  // Test access
  int getPadCount() const noexcept { return kPadCount; }
  std::vector<cuedeck::cues::PadDefinition> getVisiblePads() const
  {
    std::vector<cuedeck::cues::PadDefinition> visible;
    for (int i = 0; i < kPadCount; ++i)
      if (pads[i].hasPad())
        visible.push_back(pads[i].getPad());
    return visible;
  }
  void simulatePadClick(int number)
  {
    for (int i = 0; i < kPadCount; ++i)
      if (pads[i].hasPad() && pads[i].getPad().number == number)
      {
        pads[i].trigger();
        return;
      }
  }

private:
  class PadCell final : public juce::Component,
                        public juce::TooltipClient,
                        public juce::DragAndDropTarget,
                        public juce::FileDragAndDropTarget
  {
  public:
    void setPad(const cuedeck::cues::PadDefinition& def,
                bool playing,
                float progress,
                bool highlighted,
                bool selectedForConfig,
                bool showLocked);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    void trigger() { if (hasPad_ && onTriggered) onTriggered(); }
    bool hasPad() const noexcept { return hasPad_; }
    const cuedeck::cues::PadDefinition& getPad() const noexcept { return pad; }

    bool isInterestedInDragSource(const SourceDetails& dragSourceDetails) override;
    void itemDropped(const SourceDetails& dragSourceDetails) override;
    void itemDragEnter(const SourceDetails&) override;
    void itemDragExit(const SourceDetails&) override;
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int, int) override;

    std::function<void()> onTriggered;
    std::function<void()> onReleased;
    std::function<void()> onConfigure;
    std::function<void(const juce::String& relativePath)> onDropLibraryPath;
    std::function<void(const juce::File& file)> onDropExternalFile;
    std::function<void()> onContextImport;
    std::function<void()> onContextAssignLibrary;
    std::function<void()> onContextClear;

  private:
    void showContextMenu(juce::Point<int> screenPos);

    cuedeck::cues::PadDefinition pad;
    bool isPlaying = false;
    float playProgress = 0.0f;
    bool isHighlighted = false;
    bool isConfigSelected = false;
    bool dragOver = false;
    bool hasPad_ = false;
    bool showLocked = false;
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
  class PadConfigPanel final : public juce::Component
  {
  public:
    PadConfigPanel();
    void setPad(const std::optional<cuedeck::cues::PadDefinition>& pad, bool locked);
    void resized() override;

    std::function<void(cuedeck::cues::PadMode)> onModeChanged;
    std::function<void(bool)> onLoopChanged;
    std::function<void(const juce::String&)> onNameChanged;
    std::function<void(double)> onGainChanged;
    std::function<void()> onAssignLibrary;
    std::function<void()> onImportFile;
    std::function<void()> onClearMedia;

  private:
    void syncFromPad();
    bool suppress = false;
    bool showLocked = false;
    std::optional<cuedeck::cues::PadDefinition> current;

    juce::Label titleLabel;
    juce::Label emptyLabel;
    juce::Label nameLabel;
    juce::TextEditor nameEditor;
    juce::Label modeLabel;
    juce::ComboBox modeCombo;
    juce::ToggleButton loopToggle;
    juce::Label gainLabel;
    juce::Slider gainSlider;
    juce::Label mediaLabel;
    juce::TextButton assignLibraryButton;
    juce::TextButton importButton;
    juce::TextButton clearButton;
  };

  class PageTabViewport final : public juce::Viewport
  {
  public:
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

  private:
    juce::Point<int> tabDragScroll {};
  };

  void rebuildPageTabs(int pageCount, int currentPage);
  void layoutPadGrid(juce::Rectangle<int> area);
  void layoutTabStripContent();
  void syncConfigPanel();
  void requestPageDelta(int delta);
  void mouseDown(const juce::MouseEvent& e) override;
  void mouseDrag(const juce::MouseEvent& e) override;
  void mouseUp(const juce::MouseEvent& e) override;
  const cuedeck::cues::PadDefinition* findPagePad(int number) const;
  const cuedeck::audio::VoiceSnapshot* findVoiceForPad(const juce::String& name) const;
  static juce::String formatDuration(double sec);

  juce::Label titleLabel;
  PageTabViewport tabStripViewport;
  juce::Component tabStripContent;
  juce::OwnedArray<juce::TextButton> pageTabs;
  juce::Label padsHelpLabel;

  /** Grelha 3×3 (9 pads/página) — mais espaço de trabalho que 4×3. */
  static constexpr int kCols = 3;
  static constexpr int kRows = 3;
  static constexpr int kPadCount = kCols * kRows;
  static_assert(kPadCount == cuedeck::cues::PadBank::kPadsPerPage);
  PadCell pads[kPadCount];

  NowPlayingPanel nowPlaying;
  juce::Label nowPlayingHeader;
  PadConfigPanel configPanel;

  std::vector<cuedeck::cues::PadDefinition> pagePads;
  std::vector<cuedeck::audio::VoiceSnapshot> voices;
  int currentPage = 0;
  int pageCountCached = 1;
  int highlightedPad = -1;
  int configPadNumber = 0;
  bool showLocked = false;
  /** Separador grelha ↔ «Em reprodução» (desenhado em paintOverChildren, na folga do layout). */
  int separatorX = -1;
  int separatorY = -1;
  bool separatorVertical = true;
  /** Arrastar abas na horizontal → mudar de página (gesto tipo swipe). */
  bool tabSwipeArmed = false;
  bool tabSwipeNavigated = false;
  int tabSwipeStartX = 0;
  int tabSwipeStartViewX = 0;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadsView)
};
}

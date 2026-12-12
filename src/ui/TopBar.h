#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace cuedeck::ui
{
/** Barra superior: marca, projecto, modo, estado, engine, cronómetro e timecode. */
class TopBar final : public juce::Component
{
public:
  TopBar();
  ~TopBar() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  void setProjectName(const juce::String& name);
  void setSaved(bool saved);
  void setEngineInfo(const juce::String& info);
  void setTimecode(const juce::String& timecode);
  /** Meta do TC: fps + LOCK (frame LTC fixture) vs TC interno sem lock HW. */
  void setTimecodeMeta(int frameRate, bool locked);

  /** Cronómetro de espetáculo HH:MM:SS (vazio = oculto). */
  void setShowStopwatch(const juce::String& hhmmss, bool visible);
  /** Indicador de bloqueio Espetáculo. */
  void setShowLock(bool locked);
  /** Hint compacto CPU/áudio (ex. miss count). */
  void setAudioCpuHint(const juce::String& hint);

  std::function<void()> onStopwatchPauseToggle;
  std::function<void()> onStopwatchReset;

  /** 0 Ensaio (edição), 1 Espetáculo. Os dois botões são exclusivos. */
  std::function<void(int)> onModeChanged;

  /** Sincroniza o toggle visual com o modo da sessão (0/1). */
  void setMode(int mode);

private:
  void styleModeButton(juce::TextButton& button);
  void applyMode(int mode, bool notify);

  juce::Label brandLabel;
  juce::Label projectLabel;
  juce::Label savedLabel;
  juce::Label engineLabel;
  juce::Label conceptPill;
  juce::Label lockLabel;
  juce::Label stopwatchLabel;
  juce::TextButton stopwatchPauseBtn;
  juce::TextButton stopwatchResetBtn;
  juce::Label audioCpuLabel;
  juce::TextButton ensaioButton;
  juce::TextButton espetaculoButton;
  juce::Label timecodeLabel;
  juce::Label timecodeMetaLabel;

  int selectedMode = 0;

  bool isSaved { true };
  bool timecodeLocked { false };
  bool showLocked { false };

  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TopBar)
};
}

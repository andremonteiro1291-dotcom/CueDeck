#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace cuedeck::ui
{
/** Janela observacional: histórico cronológico interno (copiar / exportar). */
class DebugTraceWindow final : public juce::DocumentWindow
{
public:
  DebugTraceWindow();
  ~DebugTraceWindow() override;

  void closeButtonPressed() override;

private:
  class Content;
};
}

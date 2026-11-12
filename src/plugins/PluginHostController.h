#pragma once

#include "plugins/DemoGainProcessor.h"
#include "plugins/PluginHostProbe.h"

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace cuedeck::plugins
{
class PluginHostController
{
public:
  PluginHostController();
  ~PluginHostController();

  PluginHostProbeResult probe() const;
  bool openDemoEditorWindow(juce::String& error);
  void closeDemoEditorWindow();
  bool isDemoEditorOpen() const;

  /** Tenta carregar o primeiro VST3 encontrado nos caminhos padrão Windows. */
  bool tryOpenFirstSystemVst3(juce::String& detail);

private:
  class EditorWindow final : public juce::DocumentWindow
  {
  public:
    EditorWindow(const juce::String& name, juce::AudioProcessorEditor* editor)
      : DocumentWindow(name, juce::Colours::black, DocumentWindow::closeButton)
    {
      setUsingNativeTitleBar(true);
      setContentOwned(editor, true);
      setResizable(true, false);
      centreWithSize(juce::jmax(400, editor->getWidth()), juce::jmax(200, editor->getHeight()));
      setVisible(true);
    }

    void closeButtonPressed() override { setVisible(false); }
  };

  std::unique_ptr<DemoGainProcessor> demoProcessor;
  std::unique_ptr<EditorWindow> demoWindow;
  std::unique_ptr<juce::AudioPluginFormatManager> formatManager;
  std::unique_ptr<juce::AudioPluginInstance> vst3Instance;
  std::unique_ptr<EditorWindow> vst3Window;
};
}

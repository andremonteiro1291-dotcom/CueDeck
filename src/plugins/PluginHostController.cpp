#include "plugins/PluginHostController.h"
#include "app/Utf8.h"

namespace cuedeck::plugins
{
PluginHostController::PluginHostController()
{
  demoProcessor = std::make_unique<DemoGainProcessor>();
}

PluginHostController::~PluginHostController()
{
  closeDemoEditorWindow();
}

PluginHostProbeResult PluginHostController::probe() const
{
  PluginHostProbeResult r;
#if JUCE_PLUGINHOST_VST3
  r.state = Vst3HostState::HostReady;
  r.detail = (juce::String("JUCE_PLUGINHOST_VST3 activo (SDK embutido JUCE 9). ") +
              cuedeck::u8s(u8"Host VST3: inserts por master bus no Mixer (IComponent/IAudioProcessor em processo; sem IConnectionPoint OOP).")).toStdString();
  r.canOpenEditorWindow = true;
#else
  r = probeVst3Host();
#endif
  return r;
}

bool PluginHostController::openDemoEditorWindow(juce::String& error)
{
  if (demoProcessor == nullptr)
  {
    error = "Processador de prova em falta.";
    return false;
  }

  if (demoWindow != nullptr)
  {
    demoWindow->toFront(true);
    return true;
  }

  auto* editor = demoProcessor->createEditor();
  if (editor == nullptr)
  {
    error = "createEditor() falhou.";
    return false;
  }

  demoWindow = std::make_unique<EditorWindow>(cuedeck::u8s(u8"CueDeck — Edit controller (prova)"), editor);
  return true;
}

void PluginHostController::closeDemoEditorWindow()
{
  demoWindow.reset();
}

bool PluginHostController::isDemoEditorOpen() const
{
  return demoWindow != nullptr && demoWindow->isVisible();
}

}

#include "plugins/PluginHostController.h"
#include "app/Utf8.h"

namespace cuedeck::plugins
{
PluginHostController::PluginHostController()
{
  formatManager = std::make_unique<juce::AudioPluginFormatManager>();
  juce::addDefaultFormatsToManager(*formatManager);
  demoProcessor = std::make_unique<DemoGainProcessor>();
}

PluginHostController::~PluginHostController()
{
  closeDemoEditorWindow();
  vst3Window.reset();
  vst3Instance.reset();
}

PluginHostProbeResult PluginHostController::probe() const
{
  PluginHostProbeResult r;
#if JUCE_PLUGINHOST_VST3
  r.state = Vst3HostState::HostReady;
  r.detail = "JUCE_PLUGINHOST_VST3 activo (SDK embutido JUCE 9). "
             cuedeck::u8s(u8"Editor de prova interno disponível; scan VST3 de sistema opcional.");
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

  demoWindow = std::make_unique<EditorWindow>(cuedeck::u8s(u8"CueDeck — Editor de prova"), editor);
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

bool PluginHostController::tryOpenFirstSystemVst3(juce::String& detail)
{
#if ! JUCE_PLUGINHOST_VST3
  detail = "Host VST3 desactivado neste build.";
  return false;
#else
  juce::VST3PluginFormat format;
  juce::OwnedArray<juce::PluginDescription> typesFound;

  // Caminhos típicos Windows — scan leve, sem bloquear indefinidamente.
  const juce::File common("C:/Program Files/Common Files/VST3");
  if (! common.isDirectory())
  {
    detail = "Pasta VST3 de sistema inexistente; use o editor de prova interno.";
    return false;
  }

  for (const auto& entry : juce::RangedDirectoryIterator(common, true, "*.vst3", juce::File::findDirectories))
  {
    format.findAllTypesForFile(typesFound, entry.getFile().getFullPathName());
    if (! typesFound.isEmpty())
      break;
  }

  if (typesFound.isEmpty())
  {
    detail = "Nenhum VST3 encontrado em Common Files; editor de prova interno OK.";
    return false;
  }

  juce::String error;
  vst3Instance = formatManager->createPluginInstance(*typesFound[0], 48000.0, 256, error);
  if (vst3Instance == nullptr)
  {
    detail = "Falha a instanciar VST3: " + error;
    return false;
  }

  if (auto* editor = vst3Instance->createEditor())
  {
    vst3Window = std::make_unique<EditorWindow>(cuedeck::u8s(u8"CueDeck — VST3: ") + typesFound[0]->name, editor);
    detail = "VST3 aberto: " + typesFound[0]->name;
    return true;
  }

  detail = cuedeck::u8s(u8"Instância VST3 sem editor; plugin: ") + typesFound[0]->name;
  return false;
#endif
}
}

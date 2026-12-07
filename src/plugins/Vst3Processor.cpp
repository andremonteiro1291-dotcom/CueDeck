#include "Vst3Processor.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"
#include <cmath>

namespace cuedeck::plugins
{
namespace
{
void vst3EditorLog(const juce::String& line)
{
  // Garante pasta logs (AppPaths::logsDirectory) e espelho em ficheiro + consola Debug.
  const auto file = cuedeck::app::AppPaths::logsDirectory().getChildFile("vst3_editor.log");
  const auto stamp = juce::Time::getCurrentTime().toString(true, true, true, true);
  file.appendText("[" + stamp + "] " + line + "\n", false, false);
  cuedeck::diagnostics::DebugTrace::log(cuedeck::diagnostics::DebugCategory::VST3, line);
  DBG("CueDeck VST3 editor: " << line);
}
} // namespace

/**
 * Host window for IPlugView — padrão AudioPluginHost (PluginWindow):
 * - DocumentWindow com peer no ctor
 * - setContentOwned + setVisible (sem native title bar; sem toggle hide/show)
 * - getDesktopScaleFactor() == 1.0f (obrigatório no Windows com DPI ≠ 100%)
 */
class Vst3Processor::EditorWindow final : public juce::DocumentWindow
{
public:
  EditorWindow(const juce::String& title, std::unique_ptr<juce::AudioProcessorEditor> editor,
               std::function<void()> onClosed)
    : DocumentWindow(title, juce::Colours::darkgrey,
                     juce::DocumentWindow::minimiseButton | juce::DocumentWindow::closeButton),
      closedCallback(std::move(onClosed))
  {
    jassert(editor != nullptr);
    const int ew = juce::jmax(1, editor->getWidth());
    const int eh = juce::jmax(1, editor->getHeight());
    vst3EditorLog("EditorWindow ctor name=\"" + title + "\" size=" + juce::String(ew) + "x"
                  + juce::String(eh));

    setSize(juce::jmax(400, ew), juce::jmax(300, eh));
    auto* raw = editor.release();
    setContentOwned(raw, true);
    setResizable(raw->isResizable(), false);
    centreWithSize(juce::jmax(400, getWidth()), juce::jmax(300, getHeight()));
    setVisible(true);
    toFront(true);
    vst3EditorLog("EditorWindow visible peer=" + juce::String((int) (getPeer() != nullptr))
                  + " contentShowing="
                  + juce::String((int) (getContentComponent() != nullptr && getContentComponent()->isShowing())));
  }

  ~EditorWindow() override
  {
    vst3EditorLog("EditorWindow dtor");
    clearContentComponent();
  }

  void closeButtonPressed() override
  {
    if (closedCallback)
      closedCallback();
  }

  /** Como AudioPluginHost::PluginWindow — evita DPI a partir o HWND do IPlugView. */
  float getDesktopScaleFactor() const override { return 1.0f; }

private:
  std::function<void()> closedCallback;
};

Vst3Processor::Vst3Processor() = default;

Vst3Processor::~Vst3Processor()
{
  closeEditor();
  releaseResources();
}

bool Vst3Processor::showEditor(juce::String& error)
{
  error.clear();
  const auto name = instance != nullptr ? instance->getName() : juce::String("<null>");
  vst3EditorLog(cuedeck::u8s(u8"A abrir editor de «") + name + "».");

  if (! juce::MessageManager::getInstanceWithoutCreating()
      || ! juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread())
  {
    error = cuedeck::u8s(u8"A vista do edit controller só pode ser aberta na thread de mensagens.");
    vst3EditorLog(cuedeck::u8s(u8"Abrir editor: falha — fora da thread de mensagens."));
    return false;
  }
  if (instance == nullptr)
  {
    error = cuedeck::u8s(u8"A instância do plug-in VST3 (IComponent) não está carregada.");
    vst3EditorLog(cuedeck::u8s(u8"Abrir editor: falha — instância VST3 nula."));
    return false;
  }

  if (editorWindow != nullptr)
  {
    editorWindow->setVisible(true);
    editorWindow->toFront(true);
    vst3EditorLog(cuedeck::u8s(u8"Editor de «") + name + cuedeck::u8s(u8"» já existia — trazido para a frente."));
    return true;
  }

  if (auto* orphan = instance->getActiveEditor())
  {
    vst3EditorLog(cuedeck::u8s(u8"A remover editor órfão antes de recriar."));
    delete orphan;
  }

  std::unique_ptr<juce::AudioProcessorEditor> editor(instance->createEditorAndMakeActive());
  if (editor == nullptr)
  {
    error = cuedeck::u8s(u8"O edit controller não disponibiliza uma vista de editor (IPlugView).");
    vst3EditorLog(cuedeck::u8s(u8"Abrir editor: falha — createEditorAndMakeActive devolveu null."));
    return false;
  }

  vst3EditorLog(cuedeck::u8s(u8"Vista IPlugView criada (")
                + juce::String(editor->getWidth()) + "x" + juce::String(editor->getHeight()) + ").");

  editorWindow = std::make_unique<EditorWindow>(instance->getName(), std::move(editor),
                                                [this]
                                                {
                                                  juce::MessageManager::callAsync([this]
                                                  {
                                                    closeEditor();
                                                    if (editorClosedCallback)
                                                      editorClosedCallback();
                                                  });
                                                });

  const bool ok = editorWindow != nullptr && editorWindow->isVisible();
  vst3EditorLog(ok ? (cuedeck::u8s(u8"Editor de «") + name + cuedeck::u8s(u8"» visível."))
                   : cuedeck::u8s(u8"Abrir editor: falha — janela não ficou visível."));
  if (! ok)
  {
    error = cuedeck::u8s(u8"A janela do edit controller não ficou visível.");
    closeEditor();
    return false;
  }
  return true;
}

void Vst3Processor::closeEditor()
{
  jassert(editorWindow == nullptr || (juce::MessageManager::getInstanceWithoutCreating() != nullptr
          && juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread()));
  if (editorWindow != nullptr)
    vst3EditorLog("closeEditor");
  editorWindow.reset();
}

bool Vst3Processor::applyStateXml(const juce::String& stateXml, juce::String& error)
{
  error.clear();
  if (instance == nullptr)
  {
    error = cuedeck::u8s(u8"A instância do plug-in VST3 (IComponent) não está carregada.");
    return false;
  }
  if (stateXml.isEmpty())
    return true;

  juce::MemoryBlock block;
  if (! block.fromBase64Encoding(stateXml))
    return true;
  if (block.isEmpty())
    return true;
  instance->setStateInformation(block.getData(), (int) block.getSize());
  return true;
}

juce::String Vst3Processor::captureStateXml() const
{
  if (instance == nullptr)
    return {};
  juce::MemoryBlock block;
  instance->getStateInformation(block);
  if (block.isEmpty())
    return {};
  return block.toBase64Encoding();
}

bool Vst3Processor::load(const juce::String& path, const juce::String& displayName,
                         double sampleRate, int blockSize, juce::String& error)
{
  error.clear();
  const auto shortName = displayName.isNotEmpty() ? displayName
                                                  : juce::File(path).getFileNameWithoutExtension();
  if (instance != nullptr || ! std::isfinite(sampleRate) || sampleRate <= 0.0 || blockSize <= 0)
  {
    error = cuedeck::u8s(u8"Instância existente ou sample rate / block size inválidos.");
    vst3EditorLog(cuedeck::u8s(u8"Carregar «") + shortName
                  + cuedeck::u8s(u8"»: return antecipado — ") + error);
    return false;
  }
#if JUCE_PLUGINHOST_VST3
  const juce::File file(path);
  // .vst3 no Windows é pasta-bundle; exists() + extensão bastam.
  if (! file.isAbsolutePath(path) || ! file.exists() || ! file.hasFileExtension("vst3"))
  {
    error = cuedeck::u8s(u8"Indique o caminho absoluto de um módulo VST3 (.vst3) existente.");
    vst3EditorLog(cuedeck::u8s(u8"Carregar «") + shortName
                  + cuedeck::u8s(u8"»: caminho inválido ou ficheiro em falta (") + path + ").");
    return false;
  }
  juce::VST3PluginFormat format;
  juce::OwnedArray<juce::PluginDescription> descriptions;
  format.findAllTypesForFile(descriptions, file.getFullPathName());
  const juce::PluginDescription* selected = nullptr;
  const juce::PluginDescription* onlyEffect = nullptr;
  int effectCount = 0;
  for (const auto* description : descriptions)
  {
    if (description->isInstrument)
      continue;
    onlyEffect = description;
    ++effectCount;
    if (displayName.isNotEmpty() && description->name == displayName)
      selected = description;
  }
  if (selected == nullptr && effectCount == 1)
    selected = onlyEffect;
  if (selected == nullptr && effectCount > 1)
  {
    error = cuedeck::u8s(u8"O módulo contém vários processadores; indique um nome inequívoco.");
    vst3EditorLog(cuedeck::u8s(u8"Carregar «") + shortName
                  + cuedeck::u8s(u8"»: vários processadores no módulo — nome ambíguo."));
    return false;
  }
  if (selected == nullptr)
  {
    error = cuedeck::u8s(u8"Não foi encontrado um processador VST3 (IAudioProcessor) correspondente.");
    vst3EditorLog(cuedeck::u8s(u8"Carregar «") + shortName
                  + cuedeck::u8s(u8"»: nenhum processador de efeito encontrado no .vst3."));
    return false;
  }

  // Padrão canónico (AudioPluginHost / Jules): createPluginInstance na message thread
  // no carregamento — NÃO adiar até ao start do áudio. O editor (IPlugView) depende disto.
  juce::addDefaultFormatsToManager(formatManager);
  instance = formatManager.createPluginInstance(*selected, sampleRate, blockSize, error);
  if (instance == nullptr)
  {
    vst3EditorLog(cuedeck::u8s(u8"Plugin «") + shortName
                  + cuedeck::u8s(u8"»: falha createPluginInstance — ")
                  + (error.isNotEmpty() ? error : cuedeck::u8s(u8"sem detalhe.")));
    return false;
  }

  vst3EditorLog(cuedeck::u8s(u8"Plugin «") + instance->getName()
                + cuedeck::u8s(u8"»: instância criada."));

  // Layout estéreo preferido; se falhar, manter a instância (editor continua utilizável).
  const bool layoutOk = configureStereoLayout();
  if (! layoutOk)
    vst3EditorLog(cuedeck::u8s(u8"Plugin «") + instance->getName()
                  + cuedeck::u8s(u8"»: layout estéreo falhou — instância mantida para o editor."));

  instance->setRateAndBufferSizeDetails(sampleRate, blockSize);
  instance->prepareToPlay(sampleRate, blockSize);
  prepared = true;
  error.clear();
  return true;
#else
  juce::ignoreUnused(path, displayName);
  error = cuedeck::u8s(u8"O suporte VST3 está desativado nesta compilação.");
  vst3EditorLog(error);
  return false;
#endif
}

bool Vst3Processor::prepareToPlay(double sampleRate, int blockSize)
{
  if (instance == nullptr || ! std::isfinite(sampleRate) || sampleRate <= 0.0 || blockSize <= 0)
    return false;
  releaseResources();
  configureStereoLayout(); // best-effort
  instance->setRateAndBufferSizeDetails(sampleRate, blockSize);
  instance->prepareToPlay(sampleRate, blockSize);
  prepared = true;
  return true;
}

bool Vst3Processor::configureStereoLayout()
{
  if (instance == nullptr || instance->getBusCount(true) < 1 || instance->getBusCount(false) < 1)
    return false;

  auto layout = instance->getBusesLayout();
  layout.inputBuses.set(0, juce::AudioChannelSet::stereo());
  layout.outputBuses.set(0, juce::AudioChannelSet::stereo());
  for (int i = 1; i < layout.inputBuses.size(); ++i)
    layout.inputBuses.set(i, juce::AudioChannelSet::disabled());
  for (int i = 1; i < layout.outputBuses.size(); ++i)
    layout.outputBuses.set(i, juce::AudioChannelSet::disabled());

  if (instance->setBusesLayout(layout)
      && instance->getTotalNumInputChannels() == 2
      && instance->getTotalNumOutputChannels() == 2)
    return true;

  // Fallback: aceitar o layout por omissão do plug-in (ex. NDI / configs especiais).
  instance->enableAllBuses();
  return instance->getTotalNumOutputChannels() > 0;
}

void Vst3Processor::processBlock(juce::AudioBuffer<float>& buffer)
{
  if (! prepared || instance == nullptr || instance->isSuspended())
    return;
  if (! enabled)
    return;
  // Cadeia CueDeck é estéreo; se o plug-in tiver outro layout, só processa quando casar.
  if (buffer.getNumChannels() != 2 || instance->getTotalNumInputChannels() < 1
      || instance->getTotalNumOutputChannels() < 1)
    return;
  midi.clear();
  instance->processBlock(buffer, midi);
}

void Vst3Processor::releaseResources()
{
  if (instance != nullptr && prepared)
  {
    prepared = false;
    instance->releaseResources();
  }
}

int Vst3Processor::getLatencySamples() const
{
  if (! enabled)
    return 0;
  return instance != nullptr && prepared ? juce::jmax(0, instance->getLatencySamples()) : 0;
}
}

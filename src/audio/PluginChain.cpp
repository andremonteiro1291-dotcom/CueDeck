#include "PluginChain.h"
#include "app/Utf8.h"
#include "diagnostics/DebugTrace.h"
#include "plugins/BuiltinEffects.h"
#include <cmath>
#include <limits>

namespace cuedeck::audio
{
namespace
{
bool applyBuiltinStateXml(juce::AudioProcessor* processor, const juce::String& stateXml, juce::String& error)
{
  error.clear();
  if (processor == nullptr)
  {
    error = cuedeck::u8s(u8"O efeito interno não está carregado.");
    return false;
  }
  if (stateXml.isEmpty())
    return true;
  juce::MemoryBlock block;
  if (! block.fromBase64Encoding(stateXml))
    return true;
  if (block.isEmpty())
    return true;
  processor->setStateInformation(block.getData(), (int) block.getSize());
  return true;
}

juce::String captureBuiltinStateXml(juce::AudioProcessor* processor)
{
  if (processor == nullptr)
    return {};
  juce::MemoryBlock block;
  processor->getStateInformation(block);
  if (block.isEmpty())
    return {};
  return block.toBase64Encoding();
}
}

class PluginChain::BuiltinEditorWindow final : public juce::DocumentWindow
{
public:
  BuiltinEditorWindow(const juce::String& title, std::unique_ptr<juce::AudioProcessorEditor> editor,
                       std::function<void()> onClosed)
    : DocumentWindow(title, juce::Colours::darkgrey, juce::DocumentWindow::closeButton, false),
      closedCallback(std::move(onClosed))
  {
    jassert(editor != nullptr);
    setUsingNativeTitleBar(true);
    setResizable(true, false);
    setContentOwned(editor.release(), true);
    if (auto* c = getContentComponent())
      setContentComponentSize(juce::jmax(520, c->getWidth()), juce::jmax(320, c->getHeight()));
    else
      setSize(520, 320);
    addToDesktop(getDesktopWindowStyleFlags());
    centreWithSize(juce::jmax(520, getWidth()), juce::jmax(320, getHeight()));
    setVisible(true);
    toFront(true);
  }

  ~BuiltinEditorWindow() override { clearContentComponent(); }

  void closeButtonPressed() override
  {
    if (closedCallback)
      closedCallback();
  }

private:
  std::function<void()> closedCallback;
};

PluginChain::PluginEntry::PluginEntry() = default;
PluginChain::PluginEntry::~PluginEntry() = default;
PluginChain::PluginEntry::PluginEntry(PluginEntry&&) noexcept = default;
PluginChain::PluginEntry& PluginChain::PluginEntry::operator=(PluginEntry&&) noexcept = default;
PluginChain::~PluginChain() = default;

void PluginChain::closeBuiltinEditor(PluginEntry& entry)
{
  entry.builtinEditor.reset();
}

bool PluginChain::showBuiltinEditor(PluginEntry& entry, int index, juce::String& error)
{
  error.clear();
  if (! juce::MessageManager::getInstanceWithoutCreating()
      || ! juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread())
  {
    error = cuedeck::u8s(u8"A vista do editor só pode ser aberta na thread de mensagens.");
    return false;
  }
  if (entry.builtin == nullptr)
  {
    error = cuedeck::u8s(u8"O efeito interno não está carregado.");
    return false;
  }
  if (entry.builtinEditor == nullptr)
  {
    if (! entry.builtin->hasEditor())
    {
      error = cuedeck::u8s(u8"Este efeito não tem editor gráfico.");
      return false;
    }
    if (entry.builtin->getActiveEditor() != nullptr)
      closeBuiltinEditor(entry);
    std::unique_ptr<juce::AudioProcessorEditor> editor(entry.builtin->createEditorAndMakeActive());
    if (editor == nullptr)
    {
      error = cuedeck::u8s(u8"Não foi possível criar o editor do efeito interno.");
      return false;
    }
    cuedeck::diagnostics::DebugTrace::log(
      cuedeck::diagnostics::DebugCategory::PluginChain,
      cuedeck::u8s(u8"Editor built-in «") + entry.displayName
        + cuedeck::u8s(u8"» (") + editor->getName() + "), "
        + juce::String(editor->getWidth()) + "x" + juce::String(editor->getHeight()) + ".");
    entry.builtinEditor = std::make_unique<BuiltinEditorWindow>(entry.builtin->getName(), std::move(editor),
      [this, index]()
      {
        juce::MessageManager::callAsync([this, index]
        {
          if (juce::isPositiveAndBelow(index, (int) processors.size()))
            closeBuiltinEditor(processors[(size_t) index]);
          if (editorClosedCallback)
            editorClosedCallback(index);
        });
      });
  }
  entry.builtinEditor->setVisible(true);
  entry.builtinEditor->toFront(true);
  return true;
}

void PluginChain::processBlock(juce::AudioBuffer<float>& buffer)
{
  if (! prepared)
    return;
  for (auto& entry : processors)
  {
    if (! entry.enabled)
      continue;
    if (entry.vst3)
      entry.vst3->processBlock(buffer);
    else if (entry.builtin)
    {
      midiScratch.clear();
      entry.builtin->processBlock(buffer, midiScratch);
    }
  }
}

bool PluginChain::loadEntryInstance(PluginEntry& entry, double sampleRate, int blockSize, juce::String& error)
{
  using cuedeck::diagnostics::DebugCategory;
  using cuedeck::diagnostics::DebugTrace;

  error.clear();
  if (entry.vst3 != nullptr && entry.vst3->hasPluginInstance())
    return true;
  if (entry.builtin != nullptr)
    return true;

  const auto label = entry.displayName.isNotEmpty()
                       ? entry.displayName
                       : juce::File(entry.pluginId).getFileNameWithoutExtension();

  if (cuedeck::plugins::isBuiltinEffectId(entry.pluginId))
  {
    // ZL Equalizer / Compressor / Limiter: VST3 oficiais empacotados (AGPLv3).
    // Não compilamos a fork Clang/JUCE da ZL no alvo MSVC do CueDeck.
    if (cuedeck::plugins::isBundledZlBuiltinId(entry.pluginId))
    {
      const auto bundle = cuedeck::plugins::resolveBundledZlPluginPath(entry.pluginId);
      if (! bundle.exists())
      {
        error = cuedeck::u8s(u8"Plugin ZL empacotado em falta: ") + entry.pluginId
                + cuedeck::u8s(u8" (coloque o .vst3 em plugins/ junto do CueDeck.exe).");
        DebugTrace::log(DebugCategory::PluginChain, error);
        return false;
      }

      DebugTrace::log(DebugCategory::PluginChain,
                      cuedeck::u8s(u8"A carregar ZL built-in «") + label
                        + cuedeck::u8s(u8"» de ") + bundle.getFullPathName());
      auto processor = std::make_unique<cuedeck::plugins::Vst3Processor>();
      if (! processor->load(bundle.getFullPathName(), entry.displayName, sampleRate, blockSize, error))
      {
        DebugTrace::log(DebugCategory::PluginChain,
                        cuedeck::u8s(u8"Falha ao carregar ZL «") + label + cuedeck::u8s(u8"»: ")
                          + (error.isNotEmpty() ? error : cuedeck::u8s(u8"sem detalhe.")));
        return false;
      }
      processor->setEnabled(entry.enabled);
      if (entry.stateXml.isNotEmpty())
      {
        juce::String stateError;
        if (! processor->applyStateXml(entry.stateXml, stateError))
        {
          error = stateError.isNotEmpty() ? stateError
                                          : cuedeck::u8s(u8"Estado do plugin ZL inválido.");
          DebugTrace::log(DebugCategory::PluginChain,
                          cuedeck::u8s(u8"Falha ao restaurar estado ZL «") + label + cuedeck::u8s(u8"»: ") + error);
          return false;
        }
      }
      entry.vst3 = std::move(processor);
      DebugTrace::log(DebugCategory::PluginChain,
                      cuedeck::u8s(u8"ZL built-in «") + label + cuedeck::u8s(u8"» carregado."));
      return true;
    }

    entry.builtin = cuedeck::plugins::createBuiltinEffect(entry.pluginId);
    if (entry.builtin == nullptr)
    {
      error = cuedeck::u8s(u8"Efeito interno desconhecido: ") + entry.displayName;
      DebugTrace::log(DebugCategory::PluginChain,
                      cuedeck::u8s(u8"Falha ao criar efeito interno «") + label + cuedeck::u8s(u8"»."));
      return false;
    }
    entry.builtin->setRateAndBufferSizeDetails(sampleRate, blockSize);
    entry.builtin->prepareToPlay(sampleRate, blockSize);
    juce::String stateError;
    if (! applyBuiltinStateXml(entry.builtin.get(), entry.stateXml, stateError) && stateError.isNotEmpty())
    {
      error = stateError;
      entry.builtin.reset();
      DebugTrace::log(DebugCategory::PluginChain,
                      cuedeck::u8s(u8"Falha ao restaurar estado do efeito «") + label
                        + cuedeck::u8s(u8"»: ") + stateError);
      return false;
    }
    DebugTrace::log(DebugCategory::PluginChain,
                    cuedeck::u8s(u8"Efeito interno «") + label + cuedeck::u8s(u8"» carregado."));
    return true;
  }

  DebugTrace::log(DebugCategory::PluginChain,
                  cuedeck::u8s(u8"A carregar VST3 «") + label + cuedeck::u8s(u8"»…"));
  auto processor = std::make_unique<cuedeck::plugins::Vst3Processor>();
  if (! processor->load(entry.pluginId, entry.displayName, sampleRate, blockSize, error))
  {
    DebugTrace::log(DebugCategory::PluginChain,
                    cuedeck::u8s(u8"Falha ao carregar «") + label + cuedeck::u8s(u8"»: ")
                      + (error.isNotEmpty() ? error : cuedeck::u8s(u8"sem detalhe.")));
    return false;
  }
  processor->setEnabled(entry.enabled);
  juce::String stateError;
  if (! processor->applyStateXml(entry.stateXml, stateError) && stateError.isNotEmpty())
  {
    error = stateError;
    DebugTrace::log(DebugCategory::PluginChain,
                    cuedeck::u8s(u8"Falha ao restaurar estado de «") + label + cuedeck::u8s(u8"»: ") + stateError);
    return false;
  }
  entry.vst3 = std::move(processor);
  DebugTrace::log(DebugCategory::PluginChain,
                  cuedeck::u8s(u8"Plugin «") + label + cuedeck::u8s(u8"»: instância criada."));
  return true;
}

bool PluginChain::ensureInstancesLoaded(double sampleRate, int blockSize, juce::String& error)
{
  error.clear();
  if (! std::isfinite(sampleRate) || sampleRate <= 0.0 || blockSize <= 0)
  {
    sampleRate = 48000.0;
    blockSize = 512;
  }

  juce::String firstError;
  for (size_t i = 0; i < processors.size(); ++i)
  {
    auto& entry = processors[i];
    juce::String slotError;
    if (! loadEntryInstance(entry, sampleRate, blockSize, slotError))
    {
      if (firstError.isEmpty())
        firstError = slotError.isNotEmpty() ? slotError
                                            : (cuedeck::u8s(u8"Falha a carregar: ") + entry.displayName);
      continue;
    }
    if (entry.vst3 != nullptr)
    {
      const int index = (int) i;
      entry.vst3->setEditorClosedCallback([this, index]
      {
        if (editorClosedCallback)
          editorClosedCallback(index);
      });
    }
  }

  if (firstError.isNotEmpty())
  {
    lastError = firstError;
    error = firstError;
    // Continua: slots que carregaram ficam disponíveis para editor/áudio.
  }
  return firstError.isEmpty();
}

bool PluginChain::prepareToPlay(double sampleRate, int blockSize)
{
  releaseResources();
  lastError.clear();
  if (! std::isfinite(sampleRate) || sampleRate <= 0.0 || blockSize <= 0)
  {
    lastError = cuedeck::u8s(u8"Configuração de áudio inválida.");
    return false;
  }

  juce::String loadError;
  ensureInstancesLoaded(sampleRate, blockSize, loadError);

  for (auto& entry : processors)
  {
    if (entry.vst3 != nullptr)
    {
      if (! entry.vst3->prepareToPlay(sampleRate, blockSize))
      {
        lastError = cuedeck::u8s(u8"Não foi possível preparar o processador VST3: ") + entry.displayName;
        // Mantém a instância (editor); só marca cadeia como não preparada para áudio neste slot.
        continue;
      }
      entry.vst3->setEnabled(entry.enabled);
    }
    else if (entry.builtin != nullptr)
    {
      entry.builtin->setRateAndBufferSizeDetails(sampleRate, blockSize);
      entry.builtin->prepareToPlay(sampleRate, blockSize);
    }
  }

  if (loadError.isNotEmpty() && lastError.isEmpty())
    lastError = loadError;
  // Só marcar prepared se todos os inserts necessários ficaram utilizáveis.
  prepared = lastError.isEmpty();
  return prepared;
}

void PluginChain::releaseResources()
{
  prepared = false;
  for (auto& entry : processors)
  {
    closeBuiltinEditor(entry);
    if (entry.vst3)
      entry.vst3->releaseResources();
    if (entry.builtin)
      entry.builtin->releaseResources();
  }
}

void PluginChain::addPlugin(const juce::String& pluginId, const juce::String& displayName,
                            bool enabled, const juce::String& stateXml)
{
  releaseResources();
  PluginEntry entry;
  entry.pluginId = pluginId;
  entry.displayName = displayName;
  entry.stateXml = stateXml;
  entry.enabled = enabled;
  processors.push_back(std::move(entry));
}

void PluginChain::clear()
{
  releaseResources();
  processors.clear();
  lastError.clear();
}

bool PluginChain::showPluginEditor(int index, juce::String& error)
{
  using cuedeck::diagnostics::DebugCategory;
  using cuedeck::diagnostics::DebugTrace;

  if (index < 0 || static_cast<size_t>(index) >= processors.size())
  {
    error = cuedeck::u8s(u8"Índice de insert inválido na cadeia.");
    DebugTrace::log(DebugCategory::PluginChain,
                    cuedeck::u8s(u8"Abrir editor: índice inválido (") + juce::String(index) + ").");
    return false;
  }
  auto& entry = processors[static_cast<size_t>(index)];
  const auto label = entry.displayName.isNotEmpty()
                       ? entry.displayName
                       : juce::File(entry.pluginId).getFileNameWithoutExtension();

  DebugTrace::log(DebugCategory::PluginChain,
                  cuedeck::u8s(u8"Abrir editor de «") + label
                    + cuedeck::u8s(u8"» — vst3=")
                    + juce::String(entry.vst3 != nullptr ? 1 : 0)
                    + cuedeck::u8s(u8" instância=")
                    + juce::String(entry.vst3 != nullptr && entry.vst3->hasPluginInstance() ? 1 : 0)
                    + cuedeck::u8s(u8" builtin=")
                    + juce::String(entry.builtin != nullptr ? 1 : 0) + ".");

  // Instância no carregamento do slot (não depende do motor de áudio estar a correr).
  if ((entry.vst3 == nullptr || ! entry.vst3->hasPluginInstance()) && entry.builtin == nullptr)
  {
    DebugTrace::log(DebugCategory::PluginChain,
                    cuedeck::u8s(u8"Instância em falta para «") + label
                      + cuedeck::u8s(u8"» — a tentar carregar agora."));
    if (! loadEntryInstance(entry, 48000.0, 512, error))
    {
      if (error.isEmpty())
        error = lastError.isNotEmpty() ? lastError
                                       : cuedeck::u8s(u8"A instância do efeito não está carregada.");
      DebugTrace::log(DebugCategory::PluginChain,
                      cuedeck::u8s(u8"Abrir editor: falha ao carregar «") + label + cuedeck::u8s(u8"»: ") + error);
      return false;
    }
    if (entry.vst3 != nullptr)
    {
      entry.vst3->setEditorClosedCallback([this, index]
      {
        if (editorClosedCallback)
          editorClosedCallback(index);
      });
    }
  }

  if (entry.vst3 != nullptr)
  {
    const bool ok = entry.vst3->showEditor(error);
    DebugTrace::log(DebugCategory::PluginChain,
                    ok ? (cuedeck::u8s(u8"Editor VST3 de «") + label + cuedeck::u8s(u8"» aberto."))
                       : (cuedeck::u8s(u8"Abrir editor VST3 «") + label + cuedeck::u8s(u8"»: ")
                          + (error.isNotEmpty() ? error : cuedeck::u8s(u8"falha."))));
    return ok;
  }
  if (entry.builtin != nullptr)
  {
    const bool ok = showBuiltinEditor(entry, index, error);
    DebugTrace::log(DebugCategory::PluginChain,
                    ok ? (cuedeck::u8s(u8"Editor interno de «") + label + cuedeck::u8s(u8"» aberto."))
                       : (cuedeck::u8s(u8"Abrir editor interno «") + label + cuedeck::u8s(u8"»: ")
                          + (error.isNotEmpty() ? error : cuedeck::u8s(u8"falha."))));
    return ok;
  }

  error = lastError.isNotEmpty() ? lastError
                                 : cuedeck::u8s(u8"A instância do efeito não está carregada.");
  DebugTrace::log(DebugCategory::PluginChain,
                  cuedeck::u8s(u8"Abrir editor: sem instância para «") + label + cuedeck::u8s(u8"»."));
  return false;
}

void PluginChain::closePluginEditors()
{
  for (auto& entry : processors)
  {
    closeBuiltinEditor(entry);
    if (entry.vst3)
      entry.vst3->closeEditor();
  }
}

bool PluginChain::hasPluginEditors() const noexcept
{
  for (const auto& entry : processors)
  {
    if (entry.vst3 && entry.vst3->hasEditorWindow())
      return true;
    if (entry.builtinEditor)
      return true;
  }
  return false;
}

bool PluginChain::getPluginStateXml(int index, juce::String& outState) const
{
  outState.clear();
  if (index < 0 || static_cast<size_t>(index) >= processors.size())
    return false;
  const auto& entry = processors[static_cast<size_t>(index)];
  if (entry.vst3 && entry.vst3->hasPluginInstance())
  {
    outState = entry.vst3->captureStateXml();
    return true;
  }
  if (entry.builtin)
  {
    outState = captureBuiltinStateXml(entry.builtin.get());
    return outState.isNotEmpty();
  }
  return false;
}

int PluginChain::getTotalLatency() const
{
  int total = 0;
  if (! prepared)
    return total;
  for (const auto& entry : processors)
  {
    if (! entry.enabled)
      continue;
    int latency = 0;
    if (entry.vst3)
      latency = entry.vst3->getLatencySamples();
    else if (entry.builtin)
      latency = juce::jmax(0, entry.builtin->getLatencySamples());
    if (latency > std::numeric_limits<int>::max() - total)
      return std::numeric_limits<int>::max();
    total += latency;
  }
  return total;
}
}
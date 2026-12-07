#include "Vst3Processor.h"
#include "app/Utf8.h"
#include <cmath>

namespace cuedeck::plugins
{
class Vst3Processor::EditorWindow final : public juce::DocumentWindow
{
public:
    EditorWindow(const juce::String& title, std::unique_ptr<juce::AudioProcessorEditor> editor,
                 std::function<void()> onClosed)
        : DocumentWindow(title, juce::Colours::darkgrey, juce::DocumentWindow::closeButton),
          closedCallback(std::move(onClosed))
    {
        setUsingNativeTitleBar(true);
        setResizable(editor->isResizable(), false);
        setContentOwned(editor.release(), true);
        centreWithSize(getWidth(), getHeight());
    }

    void closeButtonPressed() override
    {
        setVisible(false);
        if (closedCallback)
            closedCallback();
    }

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
    if (!juce::MessageManager::getInstanceWithoutCreating()
        || !juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread())
    {
        error = cuedeck::u8s(u8"A vista do edit controller só pode ser aberta na thread de mensagens.");
        return false;
    }
    if (instance == nullptr)
    {
        error = cuedeck::u8s(u8"A instância do plug-in VST3 (IComponent) não está carregada.");
        return false;
    }
    if (editorWindow == nullptr)
    {
        if (!instance->hasEditor())
        {
            error = cuedeck::u8s(u8"O edit controller não disponibiliza uma vista de editor (IPlugView).");
            return false;
        }
        std::unique_ptr<juce::AudioProcessorEditor> editor(instance->createEditorAndMakeActive());
        if (editor == nullptr)
        {
            error = cuedeck::u8s(u8"Não foi possível criar a vista do edit controller.");
            return false;
        }
        editorWindow = std::make_unique<EditorWindow>(instance->getName(), std::move(editor),
                                                      [this]
                                                      {
                                                          if (editorClosedCallback)
                                                              editorClosedCallback();
                                                      });
    }
    editorWindow->setVisible(true);
    editorWindow->toFront(true);
    return true;
}

void Vst3Processor::closeEditor()
{
    jassert(editorWindow == nullptr || (juce::MessageManager::getInstanceWithoutCreating() != nullptr
            && juce::MessageManager::getInstanceWithoutCreating()->isThisTheMessageThread()));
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
    {
        // Projectos antigos / texto de teste: não falhar o carregamento.
        return true;
    }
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
    if (instance != nullptr || !std::isfinite(sampleRate) || sampleRate <= 0.0 || blockSize <= 0)
    {
        error = cuedeck::u8s(u8"Instância existente ou sample rate / block size inválidos.");
        return false;
    }
#if JUCE_PLUGINHOST_VST3
    const juce::File file(path);
    if (!file.isAbsolutePath(path) || !file.exists() || !file.hasFileExtension("vst3"))
    {
        error = cuedeck::u8s(u8"Indique o caminho absoluto de um módulo VST3 (.vst3) existente.");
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
    // O nome do ficheiro nem sempre coincide com o nome declarado pelo plug-in.
    if (selected == nullptr && effectCount == 1)
        selected = onlyEffect;
    if (selected == nullptr && effectCount > 1)
    {
        error = cuedeck::u8s(u8"O módulo contém vários processadores; indique um nome inequívoco.");
        return false;
    }
    if (selected == nullptr)
    {
        error = cuedeck::u8s(u8"Não foi encontrado um processador VST3 (IAudioProcessor) correspondente.");
        return false;
    }
    juce::addDefaultFormatsToManager(formatManager);
    instance = formatManager.createPluginInstance(*selected, sampleRate, blockSize, error);
    if (instance == nullptr)
        return false;
    if (!prepareToPlay(sampleRate, blockSize))
    {
        instance.reset();
        error = cuedeck::u8s(u8"O processador não aceita um bus de áudio principal estéreo (2 canais).");
        return false;
    }
    return true;
#else
    juce::ignoreUnused(path, displayName);
    error = cuedeck::u8s(u8"O suporte VST3 está desativado nesta compilação.");
    return false;
#endif
}

bool Vst3Processor::prepareToPlay(double sampleRate, int blockSize)
{
    if (instance == nullptr || !std::isfinite(sampleRate) || sampleRate <= 0.0 || blockSize <= 0)
        return false;
    releaseResources();
    if (!configureStereoLayout())
        return false;
    instance->setRateAndBufferSizeDetails(sampleRate, blockSize);
    instance->prepareToPlay(sampleRate, blockSize);
    prepared = true;
    return true;
}

bool Vst3Processor::configureStereoLayout()
{
    if (instance->getBusCount(true) < 1 || instance->getBusCount(false) < 1)
        return false;
    // VST3: main audio bus = kMain; aux/sidechain = kAux. Desactivar buses auxiliares
    // (IComponent::activateBus) para processar só o bus principal estéreo (2 canais in/out).
    // Equivalente host a IAudioProcessor::setBusArrangements com Stereo / Stereo.
    auto layout = instance->getBusesLayout();
    layout.inputBuses.set(0, juce::AudioChannelSet::stereo());
    layout.outputBuses.set(0, juce::AudioChannelSet::stereo());
    for (int i = 1; i < layout.inputBuses.size(); ++i)
        layout.inputBuses.set(i, juce::AudioChannelSet::disabled());
    for (int i = 1; i < layout.outputBuses.size(); ++i)
        layout.outputBuses.set(i, juce::AudioChannelSet::disabled());
    if (!instance->setBusesLayout(layout))
        return false;
    return instance->getTotalNumInputChannels() == 2 && instance->getTotalNumOutputChannels() == 2;
}

void Vst3Processor::processBlock(juce::AudioBuffer<float>& buffer)
{
    if (!prepared || instance == nullptr || buffer.getNumChannels() != 2 || instance->isSuspended())
        return;
    if (!enabled)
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
    if (!enabled)
        return 0;
    return instance != nullptr && prepared ? juce::jmax(0, instance->getLatencySamples()) : 0;
}
}

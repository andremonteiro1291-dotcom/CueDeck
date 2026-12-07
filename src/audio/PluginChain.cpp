#include "PluginChain.h"
#include "app/Utf8.h"
#include <cmath>
#include <limits>

namespace cuedeck::audio
{
void PluginChain::processBlock(juce::AudioBuffer<float>& buffer)
{
    if (!prepared)
        return;
    for (auto& entry : processors)
        if (entry.processor)
            entry.processor->processBlock(buffer);
}

bool PluginChain::prepareToPlay(double sampleRate, int blockSize)
{
    releaseResources();
    lastError.clear();
    if (!std::isfinite(sampleRate) || sampleRate <= 0.0 || blockSize <= 0)
    {
        lastError = cuedeck::u8s(u8"Configuração de áudio inválida.");
        return false;
    }
    for (size_t i = 0; i < processors.size(); ++i)
    {
        auto& entry = processors[i];
        if (!entry.processor)
        {
            auto processor = std::make_unique<cuedeck::plugins::Vst3Processor>();
            if (!processor->load(entry.pluginId, entry.displayName, sampleRate, blockSize, lastError))
            {
                releaseResources();
                return false;
            }
            processor->setEnabled(entry.enabled);
            juce::String stateError;
            if (!processor->applyStateXml(entry.stateXml, stateError) && stateError.isNotEmpty())
            {
                lastError = stateError;
                releaseResources();
                return false;
            }
            const int index = (int) i;
            processor->setEditorClosedCallback([this, index]
            {
                if (editorClosedCallback)
                    editorClosedCallback(index);
            });
            entry.processor = std::move(processor);
        }
        else if (!entry.processor->prepareToPlay(sampleRate, blockSize))
        {
            lastError = cuedeck::u8s(u8"Não foi possível preparar o processador VST3: ") + entry.displayName;
            releaseResources();
            return false;
        }
        else
        {
            entry.processor->setEnabled(entry.enabled);
        }
    }
    prepared = true;
    return true;
}

void PluginChain::releaseResources()
{
    prepared = false;
    for (auto& entry : processors)
        if (entry.processor)
            entry.processor->releaseResources();
}

void PluginChain::addPlugin(const juce::String& pluginId, const juce::String& displayName,
                            bool enabled, const juce::String& stateXml)
{
    releaseResources();
    processors.push_back({ pluginId, displayName, stateXml, enabled, nullptr });
}

void PluginChain::clear()
{
    releaseResources();
    processors.clear();
    lastError.clear();
}

bool PluginChain::showPluginEditor(int index, juce::String& error)
{
    if (index < 0 || static_cast<size_t>(index) >= processors.size())
    {
        error = cuedeck::u8s(u8"Índice de insert inválido na cadeia.");
        return false;
    }
    auto& processor = processors[static_cast<size_t>(index)].processor;
    if (!processor)
    {
        error = lastError.isNotEmpty() ? lastError
            : cuedeck::u8s(u8"A instância IComponent/IAudioProcessor não está carregada. Verifique o dispositivo de áudio.");
        return false;
    }
    return processor->showEditor(error);
}

void PluginChain::closePluginEditors()
{
    for (auto& entry : processors)
        if (entry.processor)
            entry.processor->closeEditor();
}

bool PluginChain::hasPluginEditors() const noexcept
{
    for (const auto& entry : processors)
        if (entry.processor && entry.processor->hasEditorWindow())
            return true;
    return false;
}

bool PluginChain::getPluginStateXml(int index, juce::String& outState) const
{
    outState.clear();
    if (index < 0 || static_cast<size_t>(index) >= processors.size())
        return false;
    const auto& entry = processors[static_cast<size_t>(index)];
    if (!entry.processor || !entry.processor->hasPluginInstance())
        return false;
    outState = entry.processor->captureStateXml();
    return true;
}

int PluginChain::getTotalLatency() const
{
    int total = 0;
    if (!prepared)
        return total;
    for (const auto& entry : processors)
    {
        if (!entry.processor || !entry.enabled)
            continue;
        const auto latency = entry.processor->getLatencySamples();
        if (latency > std::numeric_limits<int>::max() - total)
            return std::numeric_limits<int>::max();
        total += latency;
    }
    return total;
}
}

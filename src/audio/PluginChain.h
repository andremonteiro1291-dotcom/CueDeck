#pragma once

#include "plugins/Vst3Processor.h"
#include <functional>
#include <memory>
#include <vector>

namespace juce { class AudioProcessor; }

namespace cuedeck::audio
{
/** Host insert chain (stereo) for one CueDeck master bus.
    Each slot hosts a VST3 plug-in or um efeito CueDeck built-in.
    Mutations require audio stopped and exclusive access.
    Loading VST3 runs third-party code in-process; no OOP isolation. */
class PluginChain
{
public:
    PluginChain() = default;
    ~PluginChain();
    PluginChain(const PluginChain&) = delete;
    PluginChain& operator=(const PluginChain&) = delete;

    void processBlock(juce::AudioBuffer<float>& buffer);
    /**
     * Instancia todos os slots (createPluginInstance / built-in) e faz prepareToPlay.
     * Deve correr no carregamento da cadeia — não só quando o dispositivo de áudio abre —
     * para o IPlugView/editor estar disponível em qualquer altura (padrão AudioPluginHost).
     */
    bool prepareToPlay(double sampleRate, int blockSize);
    /**
     * Garante IComponent/AudioProcessor no slot sem exigir áudio a correr.
     * Usa sampleRate/blockSize de fallback se o motor ainda não arrancou.
     */
    bool ensureInstancesLoaded(double sampleRate, int blockSize, juce::String& error);
    void releaseResources();
    /** pluginId = absolute .vst3 path ou URI cuedeck://builtin/... */
    void addPlugin(const juce::String& pluginId, const juce::String& displayName,
                   bool enabled = true, const juce::String& stateXml = {});
    void clear();
    bool isEmpty() const { return processors.empty(); }
    bool isPrepared() const noexcept { return prepared; }
    /** Zero-based index; message thread only, off the audio callback. Opens edit controller view. */
    bool showPluginEditor(int index, juce::String& error);
    void closePluginEditors();
    bool hasPluginEditors() const noexcept;
    /** Sum of IAudioProcessor::getLatencySamples across enabled inserts (samples). */
    int getTotalLatency() const;
    const juce::String& getLastError() const { return lastError; }

    int size() const noexcept { return (int) processors.size(); }
    bool getPluginStateXml(int index, juce::String& outState) const;
    void setEditorClosedCallback(std::function<void(int index)> cb) { editorClosedCallback = std::move(cb); }

private:
    class BuiltinEditorWindow;
    struct PluginEntry;
    void closeBuiltinEditor(PluginEntry& entry);
    bool showBuiltinEditor(PluginEntry& entry, int index, juce::String& error);
    bool loadEntryInstance(PluginEntry& entry, double sampleRate, int blockSize, juce::String& error);

    struct PluginEntry
    {
        PluginEntry();
        ~PluginEntry();
        PluginEntry(PluginEntry&&) noexcept;
        PluginEntry& operator=(PluginEntry&&) noexcept;

        juce::String pluginId;
        juce::String displayName;
        juce::String stateXml;
        bool enabled = true;
        std::unique_ptr<cuedeck::plugins::Vst3Processor> vst3;
        std::unique_ptr<juce::AudioProcessor> builtin;
        std::unique_ptr<BuiltinEditorWindow> builtinEditor;
    };
    std::vector<PluginEntry> processors;
    juce::String lastError;
    bool prepared = false;
    juce::MidiBuffer midiScratch;
    std::function<void(int index)> editorClosedCallback;
};
}
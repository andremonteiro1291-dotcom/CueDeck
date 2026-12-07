#pragma once

#include "plugins/Vst3Processor.h"
#include <functional>
#include <vector>
#include <memory>

namespace cuedeck::audio
{
/** Host insert chain (stereo) for one CueDeck master bus.
    Each slot hosts a VST3 plug-in (IComponent + IAudioProcessor via JUCE).
    Mutations require audio stopped and exclusive access.
    Loading VST3 runs third-party code in-process; no OOP isolation. */
class PluginChain
{
public:
    PluginChain() = default;
    ~PluginChain() = default;
    PluginChain(const PluginChain&) = delete;
    PluginChain& operator=(const PluginChain&) = delete;

    void processBlock(juce::AudioBuffer<float>& buffer);
    /** Load and prepare every plug-in (sample rate + block size). On failure, none stay active. */
    bool prepareToPlay(double sampleRate, int blockSize);
    void releaseResources();
    /** pluginId = absolute .vst3 path; displayName selects the effect inside the module. */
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
    struct PluginEntry
    {
        juce::String pluginId;
        juce::String displayName;
        juce::String stateXml;
        bool enabled = true;
        std::unique_ptr<cuedeck::plugins::Vst3Processor> processor;
    };
    std::vector<PluginEntry> processors;
    juce::String lastError;
    bool prepared = false;
    std::function<void(int index)> editorClosedCallback;
};
}

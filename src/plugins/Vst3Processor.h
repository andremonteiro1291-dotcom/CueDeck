#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <memory>

namespace cuedeck::plugins
{
/** Host adapter for one stereo VST3 plug-in (process side).
    Maps onto Steinberg VST3: IComponent + IAudioProcessor for audio;
    IEditController / IPlugView for the editor view (opened via the JUCE host).
    IConnectionPoint messaging between processor and edit controller is owned by the
    JUCE VST3 host, not by this class. Not safe for concurrent access. */
class Vst3Processor
{
public:
    Vst3Processor();
    ~Vst3Processor();

    /** Load a plug-in from an absolute .vst3 path/bundle.
        When the module exposes several effects, displayName selects an exact name.
        Call off the audio callback, with exclusive access. Configures sample rate
        and block size for IAudioProcessor::setupProcessing / prepare. */
    bool load(const juce::String& path, const juce::String& displayName,
              double sampleRate, int blockSize, juce::String& error);
    bool prepareToPlay(double sampleRate, int blockSize);
    void processBlock(juce::AudioBuffer<float>& buffer);
    void releaseResources();
    /** Latency in samples (IAudioProcessor::getLatencySamples). */
    int getLatencySamples() const;
    bool isPrepared() const { return prepared; }
    bool hasPluginInstance() const { return instance != nullptr; }

    /** Host insert bypass: when false, audio passes dry (host-side; distinct from the
        plug-in's own kIsBypass parameter on IEditController). */
    void setEnabled(bool shouldBeEnabled) noexcept { enabled = shouldBeEnabled; }
    bool isEnabled() const noexcept { return enabled; }

    /** stateXml stores Base64 of getStateInformation (IComponent state). Invalid strings are ignored. */
    bool applyStateXml(const juce::String& stateXml, juce::String& error);
    juce::String captureStateXml() const;

    /** Message thread only. Opens the edit controller editor view (IPlugView).
        The window is owned by this processor and destroyed before the instance. */
    bool showEditor(juce::String& error);
    void closeEditor();
    bool hasEditorWindow() const noexcept { return editorWindow != nullptr; }
    /** Message thread: user closed the editor view window. */
    void setEditorClosedCallback(std::function<void()> cb) { editorClosedCallback = std::move(cb); }

private:
    class EditorWindow;
    /** Activate main stereo audio bus; deactivate aux/sidechain buses (IComponent::activateBus). */
    bool configureStereoLayout();

    // Format manager must outlive the instance it created.
    juce::AudioPluginFormatManager formatManager;
    std::unique_ptr<juce::AudioPluginInstance> instance;
    std::unique_ptr<EditorWindow> editorWindow;
    std::function<void()> editorClosedCallback;
    juce::MidiBuffer midi;
    bool prepared = false;
    bool enabled = true;
};
}

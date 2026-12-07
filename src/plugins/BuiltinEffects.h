#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace cuedeck::plugins
{
constexpr const char* kBuiltinPrefix = "cuedeck://builtin/";

bool isBuiltinEffectId(const juce::String& id);
/** Família ZL Audio empacotada como VST3 junto do EXE (editor/DSP oficiais). */
bool isBundledZlBuiltinId(const juce::String& id);
/** Pasta .vst3 resolvida (plugins/ junto do EXE ou third_party/zl_bundled). */
juce::File resolveBundledZlPluginPath(const juce::String& id);
std::unique_ptr<juce::AudioProcessor> createBuiltinEffect(const juce::String& id);
/** Descrições a acrescentar no início do catálogo FX (sempre visíveis). */
juce::Array<juce::PluginDescription> builtinEffectDescriptions();
}
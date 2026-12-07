#pragma once

#include "audio/AudioEngine.h"
#include "persistence/ProjectStore.h"

#include <vector>

namespace cuedeck::app
{
/** Severity of one app preflight-check line (startup / show readiness).
    Not a VST3 concept — plug-in validation uses host/IComponent terms separately.
    Block does not silently pick another device. */
enum class PreflightSeverity
{
  Block,
  Warn
};

struct PreflightItem
{
  PreflightSeverity severity = PreflightSeverity::Warn;
  juce::String code;
  juce::String message;
  /** Cue associada (opcional). Vazio = aviso de sistema/dispositivo. */
  juce::String cueId;
};

struct PreflightResult
{
  std::vector<PreflightItem> items;
  juce::String status;
};

/** App preflight check: read project + engine state before show / Espetáculo.
    Does not open devices, change routing, or show a dialog. Not part of the VST3
    plug-in API (IComponent / IAudioProcessor / IEditController). */
class PreflightService
{
public:
  std::vector<PreflightItem> evaluate(const cuedeck::persistence::Project& project,
                                      const cuedeck::audio::AudioEngine& engine,
                                      const juce::String& midiInputStatus = {},
                                      bool midiOutputOpen = false) const;
};
}

#pragma once

#include "audio/AudioEngine.h"
#include "persistence/ProjectStore.h"

#include <vector>

namespace cuedeck::app
{
/** Grau de uma linha de preflight. Bloqueio não escolhe outro dispositivo. */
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

/** Lê o projecto e o motor. Não abre dispositivos, não troca o routing e não mostra diálogo. */
class PreflightService
{
public:
  std::vector<PreflightItem> evaluate(const cuedeck::persistence::Project& project,
                                      const cuedeck::audio::AudioEngine& engine,
                                      const juce::String& midiInputStatus = {},
                                      bool midiOutputOpen = false) const;
};
}

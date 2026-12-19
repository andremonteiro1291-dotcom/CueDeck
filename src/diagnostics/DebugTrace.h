#pragma once

#include <juce_events/juce_events.h>
#include <juce_graphics/juce_graphics.h>
#include <deque>
#include <vector>

namespace cuedeck::diagnostics
{
/** Categorias do histórico tipo consola (ex.: grandMA2). Sem telemetria. */
enum class DebugCategory
{
  UI,
  AudioEngine,
  PluginChain,
  VST3,
  Media,
  Projeto,
  System
};

struct DebugEvent
{
  juce::int64 millisSinceEpoch = 0;
  DebugCategory category = DebugCategory::System;
  /** Frase em linguagem natural (pt-PT) do que aconteceu. */
  juce::String message;
};

class DebugTrace final : private juce::DeletedAtShutdown,
                         public juce::ChangeBroadcaster
{
public:
  static DebugTrace& instance();

  static juce::String categoryLabel(DebugCategory category);
  static juce::Colour categoryColour(DebugCategory category);
  /** Regista uma ação em linguagem natural. */
  static void log(DebugCategory category, const juce::String& naturalLanguageMessage);

  /**
   * Ciclo de vida da app (arranque / fecho). Espelha em debug_console.log e lifecycle.log.
   * Se withBacktrace=true, anexa SystemStats::getStackBacktrace().
   */
  static void logLifecycle(const juce::String& phase,
                           const juce::String& detail = {},
                           bool withBacktrace = false);

  void clear();
  /** Cópia ordenada (mais antigo → mais recente). */
  std::vector<DebugEvent> snapshot() const;
  /** Texto plano para Copiar / Exportar. */
  juce::String formatAll() const;
  bool exportToFile(const juce::File& file, juce::String& error) const;

  static constexpr size_t kMaxEvents = 2000;

private:
  DebugTrace() = default;
  ~DebugTrace() override = default;

  void append(DebugCategory category, const juce::String& message);

  mutable juce::CriticalSection lock;
  std::deque<DebugEvent> events;
};
}

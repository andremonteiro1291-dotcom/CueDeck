#pragma once

#include <juce_core/juce_core.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace cuedeck::control
{
/** Contexto em que um atalho é considerado (colisão só no mesmo contexto). */
enum class ActionContext
{
  Global,
  CuesList,
  Editor,
  Pads,
  Dialog
};

enum class ActionCategory
{
  Transport,
  List,
  Selection,
  Edit,
  Pads,
  Application
};

/** Política de auto-repetição do SO / KeyPress. */
enum class RepeatPolicy
{
  Ignore,   // GO, Play, Pause, Stop, PANIC, rearme
  Allow     // navegação
};

struct ActionDefinition
{
  juce::String id;                 // estável, ex. "transport.go"
  juce::String namePt;             // rótulo pt-PT
  ActionCategory category = ActionCategory::Application;
  ActionContext context = ActionContext::Global;
  juce::KeyPress defaultKey;
  RepeatPolicy repeat = RepeatPolicy::Ignore;
};

/** Catálogo estático de acções CueDeck (IDs estáveis). */
class ActionCatalog
{
public:
  static const std::vector<ActionDefinition>& all();
  static const ActionDefinition* find(const juce::String& id);
  static juce::String categoryLabel(ActionCategory c);
  static juce::String contextLabel(ActionContext c);
  static juce::KeyPress parseKey(const juce::String& desc);
  static juce::String formatKey(const juce::KeyPress& key);
};
}

#include "control/ActionCatalog.h"
#include "app/Utf8.h"

namespace cuedeck::control
{
namespace
{
juce::KeyPress key(int code, juce::ModifierKeys mods = {})
{
  return juce::KeyPress(code, mods, 0);
}

const std::vector<ActionDefinition>& buildCatalog()
{
  static const std::vector<ActionDefinition> catalog {
    { "transport.go", cuedeck::u8s(u8"GO"), ActionCategory::Transport, ActionContext::Global,
      key(juce::KeyPress::spaceKey), RepeatPolicy::Ignore },
    { "transport.pause_resume", cuedeck::u8s(u8"Pausa geral / Retomar"), ActionCategory::Transport, ActionContext::Global,
      key(juce::KeyPress::spaceKey, juce::ModifierKeys::ctrlModifier), RepeatPolicy::Ignore },
    { "transport.stop_all", cuedeck::u8s(u8"Parar tudo"), ActionCategory::Transport, ActionContext::Global,
      key('.', juce::ModifierKeys::ctrlModifier), RepeatPolicy::Ignore },
    { "transport.stop_selection", cuedeck::u8s(u8"Parar seleção"), ActionCategory::Transport, ActionContext::Global,
      key('.', juce::ModifierKeys::shiftModifier), RepeatPolicy::Ignore },
    { "transport.panic", cuedeck::u8s(u8"PANIC"), ActionCategory::Transport, ActionContext::Global,
      key(juce::KeyPress::escapeKey), RepeatPolicy::Ignore },
    { "transport.rearm", cuedeck::u8s(u8"Rearmar"), ActionCategory::Transport, ActionContext::Global,
      key('r'), RepeatPolicy::Ignore },
    { "transport.play", cuedeck::u8s(u8"Play (cue activa)"), ActionCategory::Transport, ActionContext::Global,
      key('p'), RepeatPolicy::Ignore },
    { "transport.next_standby", cuedeck::u8s(u8"Próxima (standby)"), ActionCategory::Transport, ActionContext::Global,
      key(juce::KeyPress::pageDownKey), RepeatPolicy::Allow },
    { "transport.prev_standby", cuedeck::u8s(u8"Anterior (standby)"), ActionCategory::Transport, ActionContext::Global,
      key(juce::KeyPress::pageUpKey), RepeatPolicy::Allow },
    { "list.prepare_selection", cuedeck::u8s(u8"Preparar seleção"), ActionCategory::List, ActionContext::CuesList,
      key(juce::KeyPress::returnKey), RepeatPolicy::Ignore },
    { "list.select_up", cuedeck::u8s(u8"Seleção para cima"), ActionCategory::Selection, ActionContext::CuesList,
      key(juce::KeyPress::upKey), RepeatPolicy::Allow },
    { "list.select_down", cuedeck::u8s(u8"Seleção para baixo"), ActionCategory::Selection, ActionContext::CuesList,
      key(juce::KeyPress::downKey), RepeatPolicy::Allow },
    { "list.select_home", cuedeck::u8s(u8"Primeira linha"), ActionCategory::Selection, ActionContext::CuesList,
      key(juce::KeyPress::homeKey), RepeatPolicy::Ignore },
    { "list.select_end", cuedeck::u8s(u8"Última linha"), ActionCategory::Selection, ActionContext::CuesList,
      key(juce::KeyPress::endKey), RepeatPolicy::Ignore },
    // Ctrl+E está reservado à exportação da folha de cues; editor fica sem predefinição até haver UI.
    { "edit.open_audio", cuedeck::u8s(u8"Abrir editor de áudio"), ActionCategory::Edit, ActionContext::Global,
      {}, RepeatPolicy::Ignore },
    { "edit.undo", cuedeck::u8s(u8"Desfazer"), ActionCategory::Edit, ActionContext::Global,
      key('z', juce::ModifierKeys::ctrlModifier), RepeatPolicy::Ignore },
    { "edit.redo", cuedeck::u8s(u8"Refazer"), ActionCategory::Edit, ActionContext::Global,
      key('y', juce::ModifierKeys::ctrlModifier), RepeatPolicy::Ignore },
    { "transport.correct_last_go", cuedeck::u8s(u8"Corrigir último GO"), ActionCategory::Transport, ActionContext::Global,
      {}, RepeatPolicy::Ignore },
    { "app.save", cuedeck::u8s(u8"Guardar"), ActionCategory::Application, ActionContext::Global,
      key('s', juce::ModifierKeys::ctrlModifier), RepeatPolicy::Ignore },
    { "app.open", cuedeck::u8s(u8"Abrir projecto"), ActionCategory::Application, ActionContext::Global,
      key('o', juce::ModifierKeys::ctrlModifier), RepeatPolicy::Ignore },
    { "app.preflight", cuedeck::u8s(u8"Preflight"), ActionCategory::Application, ActionContext::Global,
      key('p', juce::ModifierKeys::ctrlModifier), RepeatPolicy::Ignore },
    { "app.debug_trace", cuedeck::u8s(u8"Painel de debug"), ActionCategory::Application, ActionContext::Global,
      key(juce::KeyPress::F12Key), RepeatPolicy::Ignore },
  };
  return catalog;
}
}

const std::vector<ActionDefinition>& ActionCatalog::all()
{
  return buildCatalog();
}

const ActionDefinition* ActionCatalog::find(const juce::String& id)
{
  for (const auto& a : all())
    if (a.id == id)
      return &a;
  return nullptr;
}

juce::String ActionCatalog::categoryLabel(ActionCategory c)
{
  switch (c)
  {
    case ActionCategory::Transport: return cuedeck::u8s(u8"Transporte");
    case ActionCategory::List: return cuedeck::u8s(u8"Lista");
    case ActionCategory::Selection: return cuedeck::u8s(u8"Sele\u00e7\u00e3o");
    case ActionCategory::Edit: return cuedeck::u8s(u8"Edi\u00e7\u00e3o");
    case ActionCategory::Pads: return "Pads";
    case ActionCategory::Application: return cuedeck::u8s(u8"Aplica\u00e7\u00e3o");
  }
  return {};
}

juce::String ActionCatalog::contextLabel(ActionContext c)
{
  switch (c)
  {
    case ActionContext::Global: return "Global";
    case ActionContext::CuesList: return cuedeck::u8s(u8"Lista de cues");
    case ActionContext::Editor: return "Editor";
    case ActionContext::Pads: return "Pads";
    case ActionContext::Dialog: return cuedeck::u8s(u8"Di\u00e1logo");
  }
  return {};
}

juce::KeyPress ActionCatalog::parseKey(const juce::String& desc)
{
  return juce::KeyPress::createFromDescription(desc);
}

juce::String ActionCatalog::formatKey(const juce::KeyPress& key)
{
  if (! key.isValid())
    return {};
  return key.getTextDescription();
}
}

#pragma once

#include "control/ActionCatalog.h"

#include <juce_core/juce_core.h>

#include <map>
#include <optional>
#include <vector>

namespace cuedeck::control
{
struct KeyBindingCollision
{
  juce::String existingActionId;
  juce::String existingActionName;
};

/**
 * Perfil de atalhos por utilizador/máquina (%APPDATA%/CueDeck/keybindings.json).
 * Independente do projecto .cuedeck.
 */
class KeyBindingStore
{
public:
  static constexpr int kSchemaVersion = 1;

  void load();
  void save() const;
  void resetToDefaults();

  juce::KeyPress getBinding(const juce::String& actionId) const;
  /** Atribui combinação. Se replaceCollision=false e houver colisão, não altera. */
  bool setBinding(const juce::String& actionId,
                  const juce::KeyPress& key,
                  bool replaceCollision,
                  KeyBindingCollision* collisionOut = nullptr);
  void clearBinding(const juce::String& actionId);

  /** Resolve acção cujo atalho coincide com a tecla no contexto dado (ou Global). */
  juce::String resolve(const juce::KeyPress& key, ActionContext context) const;

  bool exportJson(const juce::File& file, juce::String& error) const;
  /** Importação atómica: JSON inválido não altera o perfil actual. */
  bool importJson(const juce::File& file, juce::String& error);

  juce::File bindingsFile() const;
  const std::map<juce::String, juce::KeyPress>& overrides() const { return overrides_; }

  /** Serialização in-memory (testes). */
  juce::var toVar() const;
  bool fromVar(const juce::var& root, juce::String& error);

private:
  void ensureDefaultsLoaded();
  std::map<juce::String, juce::KeyPress> overrides_;
  bool loaded_ = false;
};
}

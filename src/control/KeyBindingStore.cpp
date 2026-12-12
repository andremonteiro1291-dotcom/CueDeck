#include "control/KeyBindingStore.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

namespace cuedeck::control
{
juce::File KeyBindingStore::bindingsFile() const
{
  return cuedeck::app::AppPaths::roamingRoot().getChildFile("keybindings.json");
}

void KeyBindingStore::ensureDefaultsLoaded()
{
  if (loaded_)
    return;
  loaded_ = true;
}

void KeyBindingStore::load()
{
  overrides_.clear();
  loaded_ = true;

  const auto file = bindingsFile();
  if (! file.existsAsFile())
    return;

  juce::String error;
  fromVar(juce::JSON::parse(file), error);
}

void KeyBindingStore::save() const
{
  cuedeck::app::AppPaths::ensureDirectory(cuedeck::app::AppPaths::roamingRoot());
  bindingsFile().replaceWithText(juce::JSON::toString(toVar(), true));
}

void KeyBindingStore::resetToDefaults()
{
  overrides_.clear();
}

juce::KeyPress KeyBindingStore::getBinding(const juce::String& actionId) const
{
  if (auto it = overrides_.find(actionId); it != overrides_.end())
    return it->second;

  if (const auto* def = ActionCatalog::find(actionId))
    return def->defaultKey;

  return {};
}

bool KeyBindingStore::setBinding(const juce::String& actionId,
                                 const juce::KeyPress& key,
                                 bool replaceCollision,
                                 KeyBindingCollision* collisionOut)
{
  if (ActionCatalog::find(actionId) == nullptr)
    return false;

  if (key.isValid())
  {
    const auto* self = ActionCatalog::find(actionId);
    const auto ctx = self != nullptr ? self->context : ActionContext::Global;

    for (const auto& def : ActionCatalog::all())
    {
      if (def.id == actionId)
        continue;
      if (def.context != ctx && def.context != ActionContext::Global && ctx != ActionContext::Global)
        continue;

      const auto bound = getBinding(def.id);
      if (bound.isValid() && bound == key)
      {
        if (collisionOut != nullptr)
        {
          collisionOut->existingActionId = def.id;
          collisionOut->existingActionName = def.namePt;
        }
        if (! replaceCollision)
          return false;

        overrides_[def.id] = {};
      }
    }
  }

  overrides_[actionId] = key;
  return true;
}

void KeyBindingStore::clearBinding(const juce::String& actionId)
{
  overrides_[actionId] = {};
}

juce::String KeyBindingStore::resolve(const juce::KeyPress& key, ActionContext context) const
{
  if (! key.isValid())
    return {};

  // Preferência: contexto exacto, depois Global.
  for (const auto& def : ActionCatalog::all())
  {
    if (def.context != context)
      continue;
    const auto bound = getBinding(def.id);
    if (bound.isValid() && bound == key)
      return def.id;
  }
  for (const auto& def : ActionCatalog::all())
  {
    if (def.context != ActionContext::Global)
      continue;
    const auto bound = getBinding(def.id);
    if (bound.isValid() && bound == key)
      return def.id;
  }
  return {};
}

juce::var KeyBindingStore::toVar() const
{
  auto* root = new juce::DynamicObject();
  root->setProperty("schemaVersion", kSchemaVersion);
  auto* bindings = new juce::DynamicObject();
  for (const auto& def : ActionCatalog::all())
  {
    const auto bound = getBinding(def.id);
    bindings->setProperty(def.id, ActionCatalog::formatKey(bound));
  }
  root->setProperty("bindings", juce::var(bindings));
  return juce::var(root);
}

bool KeyBindingStore::fromVar(const juce::var& root, juce::String& error)
{
  auto* obj = root.getDynamicObject();
  if (obj == nullptr)
  {
    error = cuedeck::u8s(u8"JSON de atalhos inv\u00e1lido.");
    return false;
  }

  const int version = (int) obj->getProperty("schemaVersion");
  if (version != kSchemaVersion)
  {
    error = cuedeck::u8s(u8"Vers\u00e3o de atalhos n\u00e3o suportada.");
    return false;
  }

  auto bindingsVar = obj->getProperty("bindings");
  auto* bindings = bindingsVar.getDynamicObject();
  if (bindings == nullptr)
  {
    error = cuedeck::u8s(u8"Falta o objecto bindings.");
    return false;
  }

  std::map<juce::String, juce::KeyPress> next;
  for (const auto& prop : bindings->getProperties())
  {
    const auto id = prop.name.toString();
    if (ActionCatalog::find(id) == nullptr)
      continue;
    const auto desc = prop.value.toString().trim();
    if (desc.isEmpty())
      next[id] = {};
    else
      next[id] = ActionCatalog::parseKey(desc);
  }

  overrides_ = std::move(next);
  loaded_ = true;
  return true;
}

bool KeyBindingStore::exportJson(const juce::File& file, juce::String& error) const
{
  if (file.getFullPathName().isEmpty())
  {
    error = cuedeck::u8s(u8"Caminho de exporta\u00e7\u00e3o vazio.");
    return false;
  }
  if (! file.replaceWithText(juce::JSON::toString(toVar(), true)))
  {
    error = cuedeck::u8s(u8"N\u00e3o foi poss\u00edvel escrever o ficheiro de atalhos.");
    return false;
  }
  return true;
}

bool KeyBindingStore::importJson(const juce::File& file, juce::String& error)
{
  if (! file.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro de atalhos inexistente.");
    return false;
  }

  const auto previous = overrides_;
  if (! fromVar(juce::JSON::parse(file), error))
  {
    overrides_ = previous;
    return false;
  }

  return true;
}
}

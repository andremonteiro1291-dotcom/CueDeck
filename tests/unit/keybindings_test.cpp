#include "control/ActionCatalog.h"
#include "control/KeyBindingStore.h"

#include <iostream>

int main()
{
  using namespace cuedeck::control;

  if (ActionCatalog::all().empty() || ActionCatalog::find("transport.go") == nullptr)
  {
    std::cerr << "catalog_missing\n";
    return 1;
  }

  KeyBindingStore store;
  store.resetToDefaults();

  const auto go = store.getBinding("transport.go");
  if (! go.isValid() || go != juce::KeyPress(juce::KeyPress::spaceKey))
  {
    std::cerr << "default_go_failed\n";
    return 1;
  }

  // Colisão: atribuir Space a Play sem substituir deve falhar.
  KeyBindingCollision collision;
  const bool rejected = ! store.setBinding("transport.play",
                                           juce::KeyPress(juce::KeyPress::spaceKey),
                                           false,
                                           &collision);
  if (! rejected || collision.existingActionId != "transport.go")
  {
    std::cerr << "collision_detect_failed\n";
    return 1;
  }

  // Com substituição: limpa GO e atribui a Play.
  if (! store.setBinding("transport.play", juce::KeyPress(juce::KeyPress::spaceKey), true, nullptr))
  {
    std::cerr << "collision_replace_failed\n";
    return 1;
  }
  if (store.getBinding("transport.go").isValid())
  {
    std::cerr << "collision_clear_failed\n";
    return 1;
  }

  // Roundtrip JSON.
  const auto snapshot = store.toVar();
  KeyBindingStore restored;
  juce::String err;
  if (! restored.fromVar(snapshot, err))
  {
    std::cerr << "roundtrip_failed: " << err << "\n";
    return 1;
  }
  if (restored.resolve(juce::KeyPress(juce::KeyPress::spaceKey), ActionContext::Global)
      != "transport.play")
  {
    std::cerr << "resolve_failed\n";
    return 1;
  }

  // Import inválido não altera o perfil.
  KeyBindingStore keep;
  keep.setBinding("transport.go", juce::KeyPress(juce::KeyPress::spaceKey), true, nullptr);
  const auto before = keep.toVar();
  juce::String badErr;
  if (keep.fromVar(juce::var("not-an-object"), badErr))
  {
    std::cerr << "invalid_import_accepted\n";
    return 1;
  }
  juce::String ignore;
  keep.fromVar(before, ignore);
  if (keep.resolve(juce::KeyPress(juce::KeyPress::spaceKey), ActionContext::Global) != "transport.go")
  {
    std::cerr << "invalid_import_mutated\n";
    return 1;
  }

  // Play e GO são acções distintas no catálogo.
  if (ActionCatalog::find("transport.play") == nullptr
      || ActionCatalog::find("transport.go") == ActionCatalog::find("transport.play"))
  {
    std::cerr << "play_go_not_distinct\n";
    return 1;
  }

  std::cout << "keybindings_ok\n";
  return 0;
}

#include "ui/UiRefreshGuard.h"

#include <iostream>

namespace
{
using cuedeck::ui::refresh::shouldApplyModelValue;
using cuedeck::ui::refresh::syncToggleFromModel;
}

int main()
{
  // Política pura: refresh a meio de interação NÃO escreve.
  if (shouldApplyModelValue(/*interacting*/ true, /*matches*/ false))
  {
    std::cerr << "interacting=true deveria bloquear escrita\n";
    return 1;
  }
  if (shouldApplyModelValue(true, true))
  {
    std::cerr << "interacting=true + matches ainda bloqueia\n";
    return 2;
  }
  if (shouldApplyModelValue(false, true))
  {
    std::cerr << "já igual: não deve escrever\n";
    return 3;
  }
  if (! shouldApplyModelValue(false, false))
  {
    std::cerr << "sem interação e valor diferente: deve escrever\n";
    return 4;
  }

  // Toggle real: sem rato premido, sync aplica; valor igual é no-op.
  juce::ScopedJuceInitialiser_GUI juceInit;
  juce::ToggleButton toggle { "Servidor HTTP activo" };
  toggle.setToggleState(false, juce::dontSendNotification);

  if (! syncToggleFromModel(toggle, true) || ! toggle.getToggleState())
  {
    std::cerr << "syncToggleFromModel deveria ligar o toggle\n";
    return 5;
  }
  if (syncToggleFromModel(toggle, true))
  {
    std::cerr << "segundo sync com o mesmo valor deveria ser no-op\n";
    return 6;
  }

  // Simula o bug: utilizador já pôs o toggle a true (clique), modelo ainda false
  // (servidor não arrancou / refresh antigo). Sem interação real de rato o sync
  // pode alinhar ao modelo — a protecção crítica é shouldApplyModelValue(interacting).
  // Documenta o contrato: com interacting=true o modelo NÃO ganha.
  toggle.setToggleState(true, juce::dontSendNotification);
  const bool wouldClobber = shouldApplyModelValue(/*user mid-click*/ true,
                                                   /*view true, model false*/ false);
  if (wouldClobber)
  {
    std::cerr << "regressão: refresh a meio do clique reporia o toggle\n";
    return 7;
  }

  // Com interacting=false e modelo false, o sync (após falha de start) pode alinhar —
  // isso é correcto; o clique já terminou.
  if (! syncToggleFromModel(toggle, false) || toggle.getToggleState())
  {
    std::cerr << "após interação, sync para o modelo parado deveria aplicar\n";
    return 8;
  }

  std::cout << "ui_refresh_guard_ok\n";
  return 0;
}

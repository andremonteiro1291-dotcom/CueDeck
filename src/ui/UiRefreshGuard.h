#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

namespace cuedeck::ui::refresh
{
/**
 * Protecção contra o padrão: timer/refreshAll escreve no controlo a meio do clique
 * e cancela a intenção do utilizador (visto em draftDirty de Áudio e no toggle remoto).
 *
 * Regra: não escrever no modelo→vista se o utilizador está a interagir, nem se o valor
 * já coincide (evita clear/rebuild e setToggleState redundantes).
 */
inline bool shouldApplyModelValue(bool userInteracting, bool alreadyMatches) noexcept
{
  if (userInteracting)
    return false;
  return ! alreadyMatches;
}

/** Rato premido neste componente ou num filho, ou foco de teclado na árvore. */
inline bool isInteracting(const juce::Component& component) noexcept
{
  if (component.isMouseButtonDown(true))
    return true;
  if (component.hasKeyboardFocus(true))
    return true;

  // ComboBox aberto: o menu popup conta como interação.
  if (auto* box = dynamic_cast<const juce::ComboBox*>(&component))
    if (box->isPopupActive())
      return true;

  return false;
}

/** Sincroniza botão com estado toggle (ToggleButton ou TextButton clickável). */
inline bool syncToggleFromModel(juce::Button& button, bool modelState)
{
  const bool matches = button.getToggleState() == modelState;
  if (! shouldApplyModelValue(isInteracting(button), matches))
    return false;
  button.setToggleState(modelState, juce::dontSendNotification);
  return true;
}

/** Sincroniza item seleccionado do ComboBox; no-op se interação ou já seleccionado. */
inline bool syncComboSelectedId(juce::ComboBox& box, int itemId)
{
  if (itemId <= 0)
    return false;
  const bool matches = box.getSelectedId() == itemId;
  if (! shouldApplyModelValue(isInteracting(box), matches))
    return false;
  box.setSelectedId(itemId, juce::dontSendNotification);
  return true;
}

/** Slider: só escreve se a diferença for material e não há interação. */
inline bool syncSliderFromModel(juce::Slider& slider, double modelValue, double epsilon = 0.05)
{
  const bool matches = std::abs(slider.getValue() - modelValue) <= epsilon;
  if (! shouldApplyModelValue(isInteracting(slider), matches))
    return false;
  slider.setValue(modelValue, juce::dontSendNotification);
  return true;
}
}

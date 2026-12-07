#include "ui/SideNav.h"

#include <iostream>
#include <set>

namespace
{
juce::String tooltipAt(cuedeck::ui::SideNav& nav, juce::Point<float> position)
{
  auto source = juce::Desktop::getInstance().getMainMouseSource();
  const auto now = juce::Time::getCurrentTime();
  const juce::MouseEvent event(source, position, {}, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                               &nav, &nav, now, position, now, 0, false);
  nav.mouseMove(event);
  return nav.getTooltip();
}
}

// Cada vista da navegação lateral tem de anunciar atalhos Ctrl+1…6 (patch de saídas em Ctrl+4).
int runMainComponentChecks()
{
  cuedeck::ui::SideNav nav;
  nav.setSize(220, 720);

  std::set<juce::String> shortcuts;
  for (int y = 0; y < nav.getHeight(); y += 2)
  {
    const auto tip = tooltipAt(nav, { 110.0f, (float) y });
    for (int key = 1; key <= 6; ++key)
    {
      const auto shortcut = "Ctrl+" + juce::String(key);
      if (tip.contains(shortcut)) shortcuts.insert(shortcut);
    }
  }

  if (shortcuts.size() < 5)
  {
    std::cerr << "SideNav tooltips: apenas " << shortcuts.size() << " atalhos encontrados\n";
    return 1;
  }
  if (tooltipAt(nav, { 110.0f, -10.0f }).isNotEmpty())
  {
    std::cerr << "SideNav tooltip fora dos itens deveria estar vazio\n";
    return 2;
  }
  std::cout << "main_component_ok\n";
  return 0;
}

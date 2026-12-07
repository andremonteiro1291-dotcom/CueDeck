#include "SideNav.h"
#include "app/Localization.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

#include <cmath>

namespace cuedeck::ui
{
namespace
{
constexpr int kNavWidth = 160;
constexpr int kItemHeight = 40;
constexpr int kItemGap = 4;
constexpr int kTopPad = 12;
constexpr int kSidePad = 8;
}

juce::Font SideNav::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

SideNav::SideNav()
{
  using cuedeck::app::AppView;

  retranslate();
  setSize(kNavWidth, 600);
  setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void SideNav::retranslate()
{
  using cuedeck::app::AppView;
  items = {
    { AppView::Cues, cuedeck::tr("nav.cues", u8"Cues"), {} },
    { AppView::Pads, cuedeck::tr("nav.pads", u8"Pads"), {} },
    { AppView::Mixer, cuedeck::tr("nav.mixer", u8"Mixer"), {} },
    { AppView::Biblioteca, cuedeck::tr("nav.library", u8"Biblioteca"), {} },
    { AppView::Settings, cuedeck::tr("nav.settings", u8"Configurações"), {} },
  };
  resized();
  repaint();
}

void SideNav::paint(juce::Graphics& g)
{
  using namespace tokens;

  g.fillAll(panel);

  g.setColour(border);
  g.drawVerticalLine(getWidth() - 1, 0.0f, static_cast<float>(getHeight()));

  for (size_t i = 0; i < items.size(); ++i)
  {
    const auto& item = items[i];
    const bool active = item.view == currentView;
    const bool hovered = static_cast<int>(i) == hoveredIndex;
    auto r = item.bounds.toFloat();

    if (active)
    {
      g.setColour(accent.withAlpha(0.22f));
      g.fillRoundedRectangle(r, 6.0f);
      g.setColour(accent);
      g.fillRoundedRectangle(r.getX(), r.getY() + 6.0f, 3.0f, r.getHeight() - 12.0f, 1.5f);
    }
    else if (hovered)
    {
      g.setColour(surface);
      g.fillRoundedRectangle(r, 6.0f);
    }

    const auto colour = active ? text : textSecondary;
    auto iconArea = r.removeFromLeft(36.0f).reduced(10.0f, 11.0f);
    drawItemIcon(g, item.view, iconArea, colour);

    g.setColour(colour);
    g.setFont(segoe(13.0f, active ? juce::Font::bold : juce::Font::plain));
    g.drawText(item.label, r.withTrimmedRight(8.0f), juce::Justification::centredLeft, true);
  }
}

void SideNav::resized()
{
  auto area = getLocalBounds().reduced(kSidePad, kTopPad);
  const bool settingsLast = !items.empty()
                            && items.back().view == cuedeck::app::AppView::Settings;

  // Itens principais no topo; Configurações ancorado ao fundo.
  const size_t topCount = settingsLast ? items.size() - 1 : items.size();

  for (size_t i = 0; i < topCount; ++i)
  {
    items[i].bounds = area.removeFromTop(kItemHeight);
    area.removeFromTop(kItemGap);
  }

  if (settingsLast)
  {
    auto bottom = getLocalBounds().reduced(kSidePad, kTopPad);
    items.back().bounds = bottom.removeFromBottom(kItemHeight);
  }
}

void SideNav::mouseDown(const juce::MouseEvent& event)
{
  const int idx = indexAt(event.getPosition());
  if (idx < 0)
    return;

  const auto view = items[static_cast<size_t>(idx)].view;
  if (view == currentView)
    return;

  setCurrentView(view);

  if (onViewChanged)
    onViewChanged(view);
}

void SideNav::mouseMove(const juce::MouseEvent& event)
{
  const int idx = indexAt(event.getPosition());
  if (idx != hoveredIndex)
  {
    hoveredIndex = idx;
    repaint();
  }
}

void SideNav::mouseExit(const juce::MouseEvent&)
{
  if (hoveredIndex != -1)
  {
    hoveredIndex = -1;
    repaint();
  }
}

juce::String SideNav::getTooltip()
{
  using cuedeck::app::AppView;
  if (! juce::isPositiveAndBelow(hoveredIndex, (int) items.size()))
    return {};
  switch (items[(size_t) hoveredIndex].view)
  {
    case AppView::Cues:
      return cuedeck::tr("nav.tip.cues", u8"Cues - lista de operação e standby (Ctrl+1)");
    case AppView::Pads:
      return cuedeck::tr("nav.tip.pads", u8"Pads - disparo tátil por páginas (Ctrl+2)");
    case AppView::Mixer:
      return cuedeck::tr("nav.tip.mixer", u8"Mixer - ganhos/mute/solo dos buses no PA (Ctrl+3)");
    case AppView::Biblioteca:
      return cuedeck::tr("nav.tip.library", u8"Biblioteca - media do projecto (Ctrl+6)");
    case AppView::Settings:
      return cuedeck::tr("nav.tip.settings", u8"Configurações - dispositivos e sync (Ctrl+4/5)");
    case AppView::Routing:
      return {};
    default:
      break;
  }
  return {};
}

void SideNav::setCurrentView(cuedeck::app::AppView view)
{
  if (currentView == view)
    return;

  currentView = view;
  repaint();
}

int SideNav::indexAt(juce::Point<int> pos) const
{
  for (size_t i = 0; i < items.size(); ++i)
    if (items[i].bounds.contains(pos))
      return static_cast<int>(i);
  return -1;
}

void SideNav::drawItemIcon(juce::Graphics& g, cuedeck::app::AppView view,
                           juce::Rectangle<float> area, juce::Colour colour) const
{
  using cuedeck::app::AppView;
  g.setColour(colour);

  switch (view)
  {
    case AppView::Cues:
    {
      juce::Path p;
      p.addTriangle(area.getX(), area.getY(),
                    area.getX(), area.getBottom(),
                    area.getRight(), area.getCentreY());
      g.fillPath(p);
      break;
    }
    case AppView::Pads:
    {
      const float gap = 2.0f;
      const float s = (area.getWidth() - gap) * 0.5f;
      g.fillRect(area.getX(), area.getY(), s, s);
      g.fillRect(area.getX() + s + gap, area.getY(), s, s);
      g.fillRect(area.getX(), area.getY() + s + gap, s, s);
      g.fillRect(area.getX() + s + gap, area.getY() + s + gap, s, s);
      break;
    }
    case AppView::Mixer:
    {
      const float w = 2.5f;
      const float gap = (area.getWidth() - 3.0f * w) / 2.0f;
      g.fillRoundedRectangle(area.getX(), area.getY() + 2.0f, w, area.getHeight() - 2.0f, 1.0f);
      g.fillRoundedRectangle(area.getX() + w + gap, area.getY(), w, area.getHeight(), 1.0f);
      g.fillRoundedRectangle(area.getX() + 2.0f * (w + gap), area.getY() + 4.0f, w,
                             area.getHeight() - 4.0f, 1.0f);
      break;
    }
    case AppView::Routing:
    {
      const float r = 2.5f;
      g.fillEllipse(area.getX(), area.getCentreY() - r, r * 2.0f, r * 2.0f);
      g.fillEllipse(area.getRight() - r * 2.0f, area.getY(), r * 2.0f, r * 2.0f);
      g.fillEllipse(area.getRight() - r * 2.0f, area.getBottom() - r * 2.0f, r * 2.0f, r * 2.0f);
      g.drawLine(area.getX() + r * 2.0f, area.getCentreY(),
                 area.getRight() - r * 2.0f, area.getY() + r, 1.5f);
      g.drawLine(area.getX() + r * 2.0f, area.getCentreY(),
                 area.getRight() - r * 2.0f, area.getBottom() - r, 1.5f);
      break;
    }
    case AppView::Biblioteca:
    {
      const float gap = 3.5f;
      const float h = 2.0f;
      const float w = area.getWidth();
      for (int i = 0; i < 3; ++i)
      {
        const float y = area.getY() + static_cast<float>(i) * (h + gap) + 1.0f;
        g.fillRoundedRectangle(area.getX(), y, w * (0.95f - static_cast<float>(i) * 0.12f), h, 1.0f);
      }
      break;
    }
    case AppView::Settings:
    {
      // Engrenagem simplificada: círculo + raios.
      const auto c = area.getCentre();
      const float outer = juce::jmin(area.getWidth(), area.getHeight()) * 0.45f;
      g.drawEllipse(c.x - outer, c.y - outer, outer * 2.0f, outer * 2.0f, 1.6f);
      g.fillEllipse(c.x - outer * 0.35f, c.y - outer * 0.35f, outer * 0.7f, outer * 0.7f);
      for (int i = 0; i < 6; ++i)
      {
        const float a = juce::MathConstants<float>::twoPi * static_cast<float>(i) / 6.0f;
        const float x1 = c.x + std::cos(a) * outer * 0.55f;
        const float y1 = c.y + std::sin(a) * outer * 0.55f;
        const float x2 = c.x + std::cos(a) * (outer + 2.0f);
        const float y2 = c.y + std::sin(a) * (outer + 2.0f);
        g.drawLine(x1, y1, x2, y2, 1.8f);
      }
      break;
    }
  }
}
}

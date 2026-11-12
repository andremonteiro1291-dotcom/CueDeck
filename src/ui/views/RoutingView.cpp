#include "ui/views/RoutingView.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

namespace cuedeck::ui
{
juce::Font RoutingView::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

RoutingView::RoutingView()
{
  using namespace tokens;

  titleLabel.setText(cuedeck::u8s(u8"Routing — Masters → dispositivos"), juce::dontSendNotification);
  titleLabel.setFont(segoe(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  titleLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(titleLabel);

  noteLabel.setText(cuedeck::u8s(u8"Validação: endpoint em falta ou indisponível não tem fallback silencioso — ")
                    + cuedeck::u8s(u8"o master fica sem saída até ser corrigido."),
                    juce::dontSendNotification);
  noteLabel.setFont(segoe(12.0f));
  noteLabel.setColour(juce::Label::textColourId, warning);
  noteLabel.setJustificationType(juce::Justification::centredLeft);
  noteLabel.setMinimumHorizontalScale(0.8f);
  noteLabel.setTooltip(cuedeck::u8s(u8"Sem fallback silencioso — master sem saída até corrigir o endpoint."));
  addAndMakeVisible(noteLabel);

  lockedNote.setText(cuedeck::u8s(u8"Espetáculo: routing bloqueado. Corrija dispositivos em Preparação."),
                     juce::dontSendNotification);
  lockedNote.setFont(segoe(11.0f));
  lockedNote.setColour(juce::Label::textColourId, accent);
  lockedNote.setJustificationType(juce::Justification::centredLeft);
  lockedNote.setMinimumHorizontalScale(0.7f);
  lockedNote.setTooltip(cuedeck::u8s(u8"Em Espetáculo o routing não muda — volte a Preparação para dispositivos."));
  lockedNote.setVisible(false);
  addChildComponent(lockedNote);
}

void RoutingView::setShowLockedHint(bool locked)
{
  lockedNote.setVisible(locked);
  titleLabel.setText(locked
                       ? cuedeck::u8s(u8"Routing — Espetáculo (só leitura)")
                       : cuedeck::u8s(u8"Routing — Masters → dispositivos"),
                     juce::dontSendNotification);
  resized();
}

juce::String RoutingView::getTooltip()
{
  const auto pos = getMouseXYRelative();
  for (const auto& row : rows)
  {
    if (! row.bounds.contains(pos))
      continue;
    if (row.valid)
      return cuedeck::u8s(u8"OK — endpoint presente. Vista só de leitura; altere dispositivos em Configurações (Preparação).");
    return cuedeck::u8s(u8"Inválido — sem dispositivo/canais. Sem fallback silencioso; corrija em Preparação.");
  }
  return {};
}
void RoutingView::paint(juce::Graphics& g)
{
  using namespace tokens;

  g.fillAll(background);
  g.setColour(panel);
  g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f);
  g.setColour(border);
  g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f, 1.0f);

  if (tableBounds.isEmpty())
    return;

  g.setColour(surface);
  g.fillRoundedRectangle(tableBounds.toFloat(), 8.0f);
  g.setColour(border);
  g.drawRoundedRectangle(tableBounds.toFloat(), 8.0f, 1.0f);

  auto header = tableBounds.withHeight(32);
  const int colBus = juce::jmax(90, tableBounds.getWidth() / 5);
  const int colDevice = juce::jmax(140, tableBounds.getWidth() / 3);
  const int colChannels = juce::jmax(80, tableBounds.getWidth() / 6);

  auto paintHeaderCell = [&](juce::Rectangle<int> cell, const juce::String& label)
  {
    g.setColour(textSecondary);
    g.setFont(segoe(11.0f, juce::Font::bold));
    g.drawText(label, cell.reduced(10, 0), juce::Justification::centredLeft);
  };

  {
    auto h = header;
    paintHeaderCell(h.removeFromLeft(colBus), "Master");
    paintHeaderCell(h.removeFromLeft(colDevice), "Dispositivo");
    paintHeaderCell(h.removeFromLeft(colChannels), "Canais");
    paintHeaderCell(h, "Estado");
  }

  g.setColour(border);
  g.drawHorizontalLine(header.getBottom(), (float) tableBounds.getX() + 8.0f,
                       (float) tableBounds.getRight() - 8.0f);

  for (const auto& row : rows)
  {
    auto r = row.bounds;
    if (r.getBottom() > tableBounds.getBottom())
      break;

    g.setColour(border.withAlpha(0.35f));
    g.drawHorizontalLine(r.getBottom(), (float) tableBounds.getX() + 8.0f,
                         (float) tableBounds.getRight() - 8.0f);

    auto cell = r;
    g.setColour(text);
    g.setFont(segoe(13.0f, juce::Font::bold));
    g.drawText(row.busName, cell.removeFromLeft(colBus).reduced(10, 0),
               juce::Justification::centredLeft);

    g.setColour(row.valid ? text : danger);
    g.setFont(segoe(12.0f));
    g.drawText(row.deviceLabel.isNotEmpty() ? row.deviceLabel : "(sem dispositivo)",
               cell.removeFromLeft(colDevice).reduced(10, 0),
               juce::Justification::centredLeft);

    g.setColour(textSecondary);
    g.drawText(row.channelsText, cell.removeFromLeft(colChannels).reduced(10, 0),
               juce::Justification::centredLeft);

    const juce::String status = row.valid ? "OK" : cuedeck::u8s(u8"Inválido");
    g.setColour(row.valid ? playing : danger);
    g.setFont(segoe(11.0f, juce::Font::bold));
    // Texto simples — não parece botão clicável (routing é só leitura).
    g.drawText(status, cell.reduced(10, 0), juce::Justification::centredLeft);
  }
}

void RoutingView::resized()
{
  auto area = getLocalBounds().reduced(14);
  titleLabel.setBounds(area.removeFromTop(26));
  area.removeFromTop(6);
  noteLabel.setBounds(area.removeFromTop(36));
  if (lockedNote.isVisible())
  {
    area.removeFromTop(4);
    lockedNote.setBounds(area.removeFromTop(18));
  }
  area.removeFromTop(10);
  tableBounds = area;

  const int rowH = 36;
  int y = tableBounds.getY() + 32;
  for (auto& row : rows)
  {
    row.bounds = { tableBounds.getX(), y, tableBounds.getWidth(), rowH };
    y += rowH;
  }
}

void RoutingView::refresh(const std::vector<cuedeck::persistence::BusDefinition>& buses,
                          const std::vector<cuedeck::persistence::RoutingEntry>& routing)
{
  rows.clear();
  rows.reserve(routing.size());

  for (const auto& entry : routing)
  {
    Row row;
    row.busId = entry.busId;
    row.busName = busNameFor(entry.busId, buses);
    row.deviceLabel = entry.deviceLabel;
    row.channelsText = formatChannels(entry.channels);
    row.valid = entry.deviceEndpointId.isNotEmpty() && entry.deviceLabel.isNotEmpty()
                && ! entry.channels.empty();
    rows.push_back(std::move(row));
  }

  resized();
  repaint();
}

juce::String RoutingView::busNameFor(const juce::String& busId,
                                     const std::vector<cuedeck::persistence::BusDefinition>& buses) const
{
  for (const auto& bus : buses)
    if (bus.id == busId)
      return bus.name;
  return busId;
}

juce::String RoutingView::formatChannels(const std::vector<int>& channels)
{
  if (channels.empty())
    return cuedeck::u8s(u8"—");

  // Canais no projecto são 0-based; UI mostra 1-based.
  juce::StringArray parts;
  for (int ch : channels)
    parts.add(juce::String(ch + 1));

  if (channels.size() == 1)
    return parts[0];

  const bool contiguous = [&]()
  {
    for (size_t i = 1; i < channels.size(); ++i)
      if (channels[i] != channels[i - 1] + 1)
        return false;
    return true;
  }();

  if (contiguous)
    return juce::String(channels.front() + 1) + cuedeck::u8s(u8" – ") + juce::String(channels.back() + 1);

  return parts.joinIntoString(", ");
}
}

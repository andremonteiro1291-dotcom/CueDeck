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

  titleLabel.setText(cuedeck::u8s(u8"Saídas de áudio"), juce::dontSendNotification);
  titleLabel.setFont(segoe(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  titleLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(titleLabel);

  noteLabel.setText(cuedeck::u8s(u8"Validação: endpoint em falta ou indisponível não tem fallback silencioso — ")
                    + cuedeck::u8s(u8"configure o dispositivo e os canais de cada saída."),
                    juce::dontSendNotification);
  noteLabel.setFont(segoe(12.0f));
  noteLabel.setColour(juce::Label::textColourId, warning);
  noteLabel.setJustificationType(juce::Justification::centredLeft);
  noteLabel.setMinimumHorizontalScale(0.8f);
  noteLabel.setTooltip(cuedeck::u8s(u8"Sem fallback silencioso — master sem saída até corrigir o endpoint."));
  addAndMakeVisible(noteLabel);

  for (auto* combo : { &busBox, &endpointBox, &deviceBox })
  {
    combo->setColour(juce::ComboBox::backgroundColourId, surface);
    combo->setColour(juce::ComboBox::textColourId, text);
    addAndMakeVisible(*combo);
  }
  endpointBox.addItem("Sem dispositivo", 1);
  endpointBox.addItem(cuedeck::u8s(u8"Saída principal"), 2);
  endpointBox.addItem(cuedeck::u8s(u8"Saída secundária"), 3);
  endpointBox.onChange = [this] { deviceBox.setEnabled(! showLocked && endpointBox.getSelectedId() == 3); };
  busBox.onChange = [this] { loadSelectedOutput(); };
  nameEditor.setTextToShowWhenEmpty(cuedeck::u8s(u8"Nome da saída"), textSecondary);
  nameEditor.setColour(juce::TextEditor::backgroundColourId, surface);
  nameEditor.setColour(juce::TextEditor::textColourId, text);
  addAndMakeVisible(nameEditor);
  for (auto* channel : { &leftChannel, &rightChannel })
  {
    channel->setSliderStyle(juce::Slider::IncDecButtons);
    channel->setTextBoxStyle(juce::Slider::TextBoxLeft, false, 80, 26);
    channel->setRange(1, 32, 1);
    channel->setValue(channel == &leftChannel ? 1 : 2);
    channel->setTextValueSuffix(channel == &leftChannel ? " (E)" : " (D)");
    channel->setTooltip(cuedeck::u8s(u8"Canal físico, numerado a partir de 1"));
    addAndMakeVisible(*channel);
  }
  applyButton.setButtonText(cuedeck::u8s(u8"Aplicar saída"));
  applyButton.onClick = [this]
  {
    const int index = busBox.getSelectedId() - 1;
    if (showLocked || ! juce::isPositiveAndBelow(index, (int) outputBuses.size()) || ! onApplyOutput) return;
    const auto endpoint = endpointBox.getSelectedId() == 2 ? "dev.primary" : (endpointBox.getSelectedId() == 3 ? "dev.secondary" : "");
    onApplyOutput(outputBuses[(size_t) index].id, nameEditor.getText(), endpoint, deviceBox.getText(),
                  (int) leftChannel.getValue() - 1, (int) rightChannel.getValue() - 1);
  };
  addAndMakeVisible(applyButton);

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
  showLocked = locked;
  lockedNote.setVisible(locked);
  for (juce::Component* component : std::array<juce::Component*, 6>{ &busBox, &endpointBox, &nameEditor, &leftChannel, &rightChannel, &applyButton })
    component->setEnabled(! locked);
  deviceBox.setEnabled(! locked && endpointBox.getSelectedId() == 3);
  titleLabel.setText(locked
                       ? cuedeck::u8s(u8"Saídas de áudio — Espetáculo")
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
      return cuedeck::u8s(u8"OK — endpoint presente. Selecione a saída acima para configurar.");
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
  auto selection = area.removeFromTop(34);
  busBox.setBounds(selection.removeFromLeft(juce::jmax(120, selection.getWidth() / 3)).reduced(2));
  nameEditor.setBounds(selection.reduced(2));
  auto destination = area.removeFromTop(38);
  endpointBox.setBounds(destination.removeFromLeft(180).reduced(2));
  deviceBox.setBounds(destination.reduced(2));
  auto channels = area.removeFromTop(38);
  leftChannel.setBounds(channels.removeFromLeft(140).reduced(2));
  rightChannel.setBounds(channels.removeFromLeft(140).reduced(2));
  applyButton.setBounds(channels.removeFromLeft(150).reduced(2));
  area.removeFromTop(12);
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
  juce::String signature;
  for (const auto& bus : buses) signature += bus.id + ":" + bus.name + ";";
  for (const auto& route : routing) signature += route.busId + ":" + route.deviceEndpointId + ":" + route.deviceLabel + formatChannels(route.channels);
  if (signature != outputSignature)
  {
    outputSignature = signature;
    outputBuses = buses;
    outputRoutes = routing;
    const int selected = juce::jmax(1, busBox.getSelectedId());
    busBox.clear(juce::dontSendNotification);
    for (int i = 0; i < (int) buses.size(); ++i) busBox.addItem(buses[(size_t) i].name, i + 1);
    busBox.setSelectedId(selected, juce::dontSendNotification);
    loadSelectedOutput();
  }
  rows.clear();
  rows.reserve(routing.size());

  for (const auto& entry : routing)
  {
    Row row;
    row.busId = entry.busId;
    row.busName = busNameFor(entry.busId, buses);
    row.deviceLabel = entry.deviceLabel;
    row.channelsText = formatChannels(entry.channels);
    row.valid = (entry.deviceEndpointId == "dev.primary" || entry.deviceEndpointId == "dev.secondary" || (entry.deviceEndpointId == "dev.wasapi.default" && entry.busId != "bus.click" && entry.busId != "bus.preview")) && entry.deviceLabel.isNotEmpty()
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
void RoutingView::setDevices(const juce::StringArray& devices)
{
  if (deviceNames == devices) return;
  deviceNames = devices;
  const auto selected = deviceBox.getText();
  deviceBox.clear(juce::dontSendNotification);
  deviceBox.addItemList(devices, 1);
  deviceBox.setText(selected, juce::dontSendNotification);
}

void RoutingView::loadSelectedOutput()
{
  const int index = busBox.getSelectedId() - 1;
  if (! juce::isPositiveAndBelow(index, (int) outputBuses.size())) return;
  const auto& bus = outputBuses[(size_t) index];
  nameEditor.setText(bus.name, false);
  endpointBox.setSelectedId(1, juce::dontSendNotification);
  for (const auto& route : outputRoutes)
  {
    if (route.busId != bus.id) continue;
    int endpoint = route.deviceEndpointId == "dev.primary" ? 2 : (route.deviceEndpointId == "dev.secondary" ? 3 : 1);
    if (route.deviceEndpointId == "dev.wasapi.default" && bus.id != "bus.click" && bus.id != "bus.preview") endpoint = 2;
    endpointBox.setSelectedId(endpoint, juce::dontSendNotification);
    deviceBox.setText(endpoint == 3 ? route.deviceLabel : juce::String(), juce::dontSendNotification);
    if (! route.channels.empty()) leftChannel.setValue(route.channels.front() + 1, juce::dontSendNotification);
    if (route.channels.size() > 1) rightChannel.setValue(route.channels[1] + 1, juce::dontSendNotification);
    break;
  }
  deviceBox.setEnabled(! showLocked && endpointBox.getSelectedId() == 3);
}

}

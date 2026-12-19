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

  titleLabel.setText(cuedeck::u8s(u8"Saídas - patch master -> dispositivo -> canais"), juce::dontSendNotification);
  titleLabel.setFont(segoe(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  titleLabel.setJustificationType(juce::Justification::centredLeft);
  addAndMakeVisible(titleLabel);

  noteLabel.setText(cuedeck::u8s(u8"Patch do host: cada master vai a um slot activo e a canais físicos. ")
                    + cuedeck::u8s(u8"Dispositivos e sample rate: Configurações → Áudio. ")
                    + cuedeck::u8s(u8"Inserts VST3: Mixer. Sem fallback silencioso se o endpoint faltar."),
                    juce::dontSendNotification);
  noteLabel.setFont(segoe(12.0f));
  noteLabel.setColour(juce::Label::textColourId, warning);
  noteLabel.setJustificationType(juce::Justification::centredLeft);
  noteLabel.setMinimumHorizontalScale(0.75f);
  noteLabel.setTooltip(cuedeck::u8s(u8"Vários masters podem partilhar a mesma placa com pares de canais diferentes."));
  addAndMakeVisible(noteLabel);

  hardwareInfoLabel.setFont(segoe(11.0f));
  hardwareInfoLabel.setColour(juce::Label::textColourId, textSecondary);
  hardwareInfoLabel.setJustificationType(juce::Justification::centredLeft);
  hardwareInfoLabel.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(hardwareInfoLabel);

  clockWarningLabel.setText(cuedeck::u8s(u8"Aviso: master e satélites têm relógios independentes — fase/amostra não garantidas."),
                            juce::dontSendNotification);
  clockWarningLabel.setFont(segoe(11.0f));
  clockWarningLabel.setColour(juce::Label::textColourId, warning);
  clockWarningLabel.setJustificationType(juce::Justification::centredLeft);
  clockWarningLabel.setMinimumHorizontalScale(0.7f);
  clockWarningLabel.setVisible(false);
  addChildComponent(clockWarningLabel);

  auto styleFieldLabel = [](juce::Label& label, const juce::String& text)
  {
    label.setText(text, juce::dontSendNotification);
    label.setFont(segoe(11.0f));
    label.setColour(juce::Label::textColourId, tokens::textSecondary);
    label.setJustificationType(juce::Justification::centredLeft);
  };
  styleFieldLabel(busFieldLabel, cuedeck::u8s(u8"Master"));
  styleFieldLabel(nameFieldLabel, cuedeck::u8s(u8"Nome"));
  styleFieldLabel(endpointFieldLabel, cuedeck::u8s(u8"Endpoint"));
  styleFieldLabel(deviceFieldLabel, cuedeck::u8s(u8"Dispositivo físico"));
  styleFieldLabel(leftFieldLabel, cuedeck::u8s(u8"Canal E"));
  styleFieldLabel(rightFieldLabel, cuedeck::u8s(u8"Canal D"));
  for (auto* label : { &busFieldLabel, &nameFieldLabel, &endpointFieldLabel, &deviceFieldLabel,
                       &leftFieldLabel, &rightFieldLabel })
    addAndMakeVisible(*label);

  for (auto* combo : { &busBox, &endpointBox, &deviceBox })
  {
    combo->setColour(juce::ComboBox::backgroundColourId, surface);
    combo->setColour(juce::ComboBox::textColourId, text);
    addAndMakeVisible(*combo);
  }
  endpointBox.addItem(cuedeck::u8s(u8"Sem dispositivo"), 1);
  endpointBox.onChange = [this] { updateEndpointDependentUi(); };
  busBox.onChange = [this] { loadSelectedOutput(); };

  nameEditor.setTextToShowWhenEmpty(cuedeck::u8s(u8"Nome do master"), textSecondary);
  nameEditor.setColour(juce::TextEditor::backgroundColourId, surface);
  nameEditor.setColour(juce::TextEditor::textColourId, text);
  addAndMakeVisible(nameEditor);

  for (auto* channel : { &leftChannel, &rightChannel })
  {
    channel->setSliderStyle(juce::Slider::IncDecButtons);
    channel->setTextBoxStyle(juce::Slider::TextBoxLeft, false, 72, 26);
    channel->setRange(1, 32, 1);
    channel->setValue(channel == &leftChannel ? 1 : 2);
    channel->setTooltip(cuedeck::u8s(u8"Canal físico 1-based. L=R = mono nesse canal."));
    addAndMakeVisible(*channel);
  }

  applyButton.setButtonText(cuedeck::u8s(u8"Aplicar saída"));
  applyButton.onClick = [this]
  {
    const int index = busBox.getSelectedId() - 1;
    if (showLocked || ! juce::isPositiveAndBelow(index, (int) outputBuses.size()) || ! onApplyOutput) return;
    juce::String endpoint;
    juce::String device;
    if (const auto* slot = selectedSlot())
    {
      endpoint = slot->id;
      device = slot->deviceName;
    }
    onApplyOutput(outputBuses[(size_t) index].id, nameEditor.getText(), endpoint, device,
                  (int) leftChannel.getValue() - 1, (int) rightChannel.getValue() - 1);
  };
  addAndMakeVisible(applyButton);

  lockedNote.setText(cuedeck::u8s(u8"Espetáculo: routing bloqueado. Corrija dispositivos em Ensaio."),
                     juce::dontSendNotification);
  lockedNote.setFont(segoe(11.0f));
  lockedNote.setColour(juce::Label::textColourId, accent);
  lockedNote.setJustificationType(juce::Justification::centredLeft);
  lockedNote.setMinimumHorizontalScale(0.7f);
  lockedNote.setTooltip(cuedeck::u8s(u8"Em Espetáculo o routing não muda — volte a Ensaio para dispositivos."));
  lockedNote.setVisible(false);
  addChildComponent(lockedNote);

  updateEndpointDependentUi();
}

void RoutingView::setEmbeddedInSettings(bool embedded)
{
  embeddedInSettings = embedded;
  titleLabel.setVisible(! embedded);
  noteLabel.setText(embedded
                      ? cuedeck::u8s(u8"Patch do host: cada master → slot activo e canais físicos. "
                                    u8"Inserts VST3: Mixer. Sem fallback silencioso se o endpoint faltar.")
                      : cuedeck::u8s(u8"Patch do host: cada master vai a um slot activo e a canais físicos. ")
                        + cuedeck::u8s(u8"Dispositivos e sample rate: Configurações → Áudio. ")
                        + cuedeck::u8s(u8"Inserts VST3: Mixer. Sem fallback silencioso se o endpoint faltar."),
                    juce::dontSendNotification);
  resized();
  repaint();
}

int RoutingView::preferredContentHeight() const
{
  int h = embeddedInSettings ? 6 : 14 + 24 + 4;
  h += 40 + 18;
  if (clockWarningLabel.isVisible())
    h += 18;
  if (lockedNote.isVisible())
    h += 20;
  h += 8 + 16 + 30 + 16 + 30 + 16 + 32 + 8 + 32;
  h += juce::jmax(1, (int) rows.size()) * 36;
  h += 14;
  return h;
}

void RoutingView::setShowLockedHint(bool locked)
{
  showLocked = locked;
  lockedNote.setVisible(locked);
  for (juce::Component* component : std::array<juce::Component*, 6>{
         &busBox, &endpointBox, &nameEditor, &leftChannel, &rightChannel, &applyButton })
    component->setEnabled(! locked);
  updateEndpointDependentUi();
  if (! embeddedInSettings)
  {
    titleLabel.setText(locked
                         ? cuedeck::u8s(u8"Saídas de áudio - Espetáculo")
                         : cuedeck::u8s(u8"Routing - Masters -> dispositivos"),
                       juce::dontSendNotification);
  }
  resized();
}

void RoutingView::setSlotHardware(const std::vector<SlotHardwareInfo>& slots)
{
  slotHardware = slots;
  // Completar nomes em falta a partir do routing (deviceLabel), sem mostrar ids internos.
  for (auto& slot : slotHardware)
    if (slot.deviceName.isEmpty())
      slot.deviceName = deviceNameFromRouting(slot.id);

  secondaryDeviceOpen = false;
  juce::StringArray parts;
  for (const auto& slot : slotHardware)
  {
    if (! slot.open && slot.deviceName.isEmpty())
      continue;
    juce::String part = displayNameForSlot(slot);
    if (slot.isMaster)
      part += cuedeck::u8s(u8" · master");
    if (slot.open)
      part += cuedeck::u8s(u8" · ") + juce::String(slot.channelCount) + cuedeck::u8s(u8" ch");
    else
      part += cuedeck::u8s(u8" · fechado");
    parts.add(part);
    if (slot.open && ! slot.isMaster)
      secondaryDeviceOpen = true;
  }
  hardwareInfoLabel.setText(parts.isEmpty()
                              ? cuedeck::u8s(u8"Slots: nenhum aberto — configure em Definições.")
                              : parts.joinIntoString(cuedeck::u8s(u8" · ")),
                            juce::dontSendNotification);
  rebuildEndpointBox();
  updateChannelLimits();
  updateEndpointDependentUi();
}

void RoutingView::rebuildEndpointBox()
{
  const int previous = endpointBox.getSelectedId();
  juce::String previousEndpoint;
  if (previous > 1 && juce::isPositiveAndBelow(previous - 2, (int) slotHardware.size()))
    previousEndpoint = slotHardware[(size_t) (previous - 2)].id;

  endpointBox.clear(juce::dontSendNotification);
  endpointBox.addItem(cuedeck::u8s(u8"Sem dispositivo"), 1);
  int selected = 1;
  for (int i = 0; i < (int) slotHardware.size(); ++i)
  {
    const auto& slot = slotHardware[(size_t) i];
    juce::String label = displayNameForSlot(slot);
    if (slot.isMaster)
      label += cuedeck::u8s(u8" (master clock)");
    else if (slot.open || slot.deviceName.isNotEmpty())
      label += cuedeck::u8s(u8" (satélite)");
    const int itemId = i + 2;
    endpointBox.addItem(label, itemId);
    if (slot.id == previousEndpoint)
      selected = itemId;
  }
  endpointBox.setSelectedId(selected, juce::dontSendNotification);
}

const RoutingView::SlotHardwareInfo* RoutingView::selectedSlot() const
{
  const int id = endpointBox.getSelectedId();
  if (id <= 1)
    return nullptr;
  const int index = id - 2;
  if (! juce::isPositiveAndBelow(index, (int) slotHardware.size()))
    return nullptr;
  return &slotHardware[(size_t) index];
}

const RoutingView::SlotHardwareInfo* RoutingView::slotForEndpoint(const juce::String& endpointId) const
{
  const auto migrated = cuedeck::persistence::migrateEndpointId(endpointId);
  for (const auto& slot : slotHardware)
    if (slot.id == migrated || slot.id == endpointId)
      return &slot;
  return nullptr;
}

juce::String RoutingView::getTooltip()
{
  const auto pos = getMouseXYRelative();
  for (const auto& row : rows)
  {
    if (! row.bounds.contains(pos))
      continue;
    if (row.valid)
      return cuedeck::u8s(u8"OK — clique para editar este master.");
    return cuedeck::u8s(u8"Inválido — sem dispositivo/canais. Sem fallback silencioso; corrija em Ensaio.");
  }
  return {};
}

void RoutingView::mouseDown(const juce::MouseEvent& e)
{
  for (int i = 0; i < (int) rows.size(); ++i)
  {
    if (! rows[(size_t) i].bounds.contains(e.getPosition()))
      continue;
    for (int b = 0; b < (int) outputBuses.size(); ++b)
      if (outputBuses[(size_t) b].id == rows[(size_t) i].busId)
      {
        busBox.setSelectedId(b + 1, juce::sendNotificationSync);
        return;
      }
  }
}

void RoutingView::paint(juce::Graphics& g)
{
  using namespace tokens;

  if (! embeddedInSettings)
  {
    g.fillAll(background);
    g.setColour(panel);
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f);
    g.setColour(border);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f, 1.0f);
  }

  if (tableBounds.isEmpty())
    return;

  g.setColour(surface);
  g.fillRoundedRectangle(tableBounds.toFloat(), 8.0f);
  g.setColour(border);
  g.drawRoundedRectangle(tableBounds.toFloat(), 8.0f, 1.0f);

  auto header = tableBounds.withHeight(32);
  const int colBus = juce::jmax(80, tableBounds.getWidth() / 6);
  const int colEndpoint = juce::jmax(90, tableBounds.getWidth() / 5);
  const int colDevice = juce::jmax(120, tableBounds.getWidth() / 4);
  const int colChannels = juce::jmax(70, tableBounds.getWidth() / 8);

  auto paintHeaderCell = [&](juce::Rectangle<int> cell, const juce::String& label)
  {
    g.setColour(textSecondary);
    g.setFont(segoe(11.0f, juce::Font::bold));
    g.drawText(label, cell.reduced(8, 0), juce::Justification::centredLeft);
  };

  {
    auto h = header;
    paintHeaderCell(h.removeFromLeft(colBus), "Master");
    paintHeaderCell(h.removeFromLeft(colEndpoint), "Endpoint");
    paintHeaderCell(h.removeFromLeft(colDevice), cuedeck::u8s(u8"Dispositivo"));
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

    const bool selected = juce::isPositiveAndBelow(busBox.getSelectedId() - 1, (int) outputBuses.size())
                          && outputBuses[(size_t) (busBox.getSelectedId() - 1)].id == row.busId;
    if (selected)
    {
      g.setColour(accent.withAlpha(0.12f));
      g.fillRect(r);
    }

    g.setColour(border.withAlpha(0.35f));
    g.drawHorizontalLine(r.getBottom(), (float) tableBounds.getX() + 8.0f,
                         (float) tableBounds.getRight() - 8.0f);

    auto cell = r;
    g.setColour(text);
    g.setFont(segoe(13.0f, juce::Font::bold));
    g.drawText(row.busName, cell.removeFromLeft(colBus).reduced(8, 0),
               juce::Justification::centredLeft);

    g.setColour(row.usesSatellite ? warning : textSecondary);
    g.setFont(segoe(12.0f));
    g.drawText(row.endpointLabel, cell.removeFromLeft(colEndpoint).reduced(8, 0),
               juce::Justification::centredLeft);

    g.setColour(row.valid ? text : danger);
    g.setFont(segoe(12.0f));
    g.drawText(row.deviceLabel.isNotEmpty() ? row.deviceLabel : "(sem dispositivo)",
               cell.removeFromLeft(colDevice).reduced(8, 0),
               juce::Justification::centredLeft);

    g.setColour(textSecondary);
    g.drawText(row.channelsText, cell.removeFromLeft(colChannels).reduced(8, 0),
               juce::Justification::centredLeft);

    const juce::String status = row.valid ? "OK" : cuedeck::u8s(u8"Inválido");
    g.setColour(row.valid ? playing : danger);
    g.setFont(segoe(11.0f, juce::Font::bold));
    g.drawText(status, cell.reduced(8, 0), juce::Justification::centredLeft);
  }
}

void RoutingView::resized()
{
  auto area = getLocalBounds().reduced(embeddedInSettings ? 0 : 14);
  if (! embeddedInSettings)
  {
    titleLabel.setBounds(area.removeFromTop(24));
    area.removeFromTop(4);
  }
  noteLabel.setBounds(area.removeFromTop(40));
  hardwareInfoLabel.setBounds(area.removeFromTop(18));
  if (clockWarningLabel.isVisible())
    clockWarningLabel.setBounds(area.removeFromTop(18));
  if (lockedNote.isVisible())
  {
    area.removeFromTop(2);
    lockedNote.setBounds(area.removeFromTop(18));
  }
  area.removeFromTop(8);

  auto labelRow = area.removeFromTop(16);
  const int half = labelRow.getWidth() / 2;
  busFieldLabel.setBounds(labelRow.removeFromLeft(half).reduced(2, 0));
  nameFieldLabel.setBounds(labelRow.reduced(2, 0));

  auto selection = area.removeFromTop(30);
  busBox.setBounds(selection.removeFromLeft(juce::jmax(120, selection.getWidth() / 2)).reduced(2));
  nameEditor.setBounds(selection.reduced(2));

  auto destLabels = area.removeFromTop(16);
  endpointFieldLabel.setBounds(destLabels.removeFromLeft(200).reduced(2, 0));
  deviceFieldLabel.setBounds(destLabels.reduced(2, 0));

  auto destination = area.removeFromTop(30);
  endpointBox.setBounds(destination.removeFromLeft(220).reduced(2));
  deviceBox.setBounds(destination.reduced(2));

  auto chLabels = area.removeFromTop(16);
  leftFieldLabel.setBounds(chLabels.removeFromLeft(130).reduced(2, 0));
  rightFieldLabel.setBounds(chLabels.removeFromLeft(130).reduced(2, 0));

  auto channels = area.removeFromTop(32);
  leftChannel.setBounds(channels.removeFromLeft(130).reduced(2));
  rightChannel.setBounds(channels.removeFromLeft(130).reduced(2));
  applyButton.setBounds(channels.removeFromLeft(150).reduced(2));
  area.removeFromTop(8);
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
  for (const auto& bus : buses)
    signature += bus.id + ":" + bus.name + ";";
  for (const auto& route : routing)
    signature += route.busId + ":" + route.deviceEndpointId + ":" + route.deviceLabel + formatChannels(route.channels);
  if (signature != outputSignature)
  {
    outputSignature = signature;
    outputBuses = buses;
    outputRoutes = routing;
    const int selected = juce::jmax(1, busBox.getSelectedId());
    busBox.clear(juce::dontSendNotification);
    for (int i = 0; i < (int) buses.size(); ++i)
      busBox.addItem(buses[(size_t) i].name, i + 1);
    busBox.setSelectedId(juce::jmin(selected, (int) buses.size()), juce::dontSendNotification);
    loadSelectedOutput();
  }
  else
  {
    outputBuses = buses;
    outputRoutes = routing;
  }

  rows.clear();
  rows.reserve(routing.size());
  bool anySatellite = false;

  for (const auto& entry : routing)
  {
    Row row;
    row.busId = entry.busId;
    row.busName = busNameFor(entry.busId, buses);
    row.endpointLabel = endpointLabelFor(entry.deviceEndpointId);
    // Preferir o nome real do device; deviceLabel do routing como reforço.
    if (row.endpointLabel.startsWithIgnoreCase("Slot ")
        && entry.deviceLabel.isNotEmpty()
        && ! entry.deviceLabel.startsWith("dev."))
      row.endpointLabel = entry.deviceLabel;
    row.deviceLabel = entry.deviceLabel.isNotEmpty() ? entry.deviceLabel : row.endpointLabel;
    row.channelsText = formatChannels(entry.channels);
    const auto* slot = slotForEndpoint(entry.deviceEndpointId);
    row.usesSatellite = slot != nullptr && ! slot->isMaster;
    anySatellite = anySatellite || row.usesSatellite;
    const bool protectedCue = isProtectedMonitorBus(entry.busId, buses);
    const auto resolved = cuedeck::persistence::migrateEndpointId(entry.deviceEndpointId);
    const bool wasapiOk = entry.deviceEndpointId == "dev.wasapi.default" && ! protectedCue;
    row.valid = (resolved.startsWith("dev.slot.") || wasapiOk)
                && entry.deviceLabel.isNotEmpty() && ! entry.channels.empty()
                && (slot == nullptr || slot->open);
    rows.push_back(std::move(row));
  }

  clockWarningLabel.setVisible(anySatellite || secondaryDeviceOpen);
  resized();
  repaint();
}

void RoutingView::updateEndpointDependentUi()
{
  deviceBox.setEnabled(false);
  if (const auto* slot = selectedSlot())
  {
    const auto name = displayNameForSlot(*slot);
    deviceBox.setText(name.isNotEmpty() && ! name.startsWithIgnoreCase("Slot ")
                        ? name
                        : cuedeck::u8s(u8"(definir em Definições)"),
                      juce::dontSendNotification);
    deviceFieldLabel.setText(slot->isMaster
                               ? cuedeck::u8s(u8"Dispositivo físico (master)")
                               : cuedeck::u8s(u8"Dispositivo físico (satélite)"),
                             juce::dontSendNotification);
  }
  else
  {
    deviceBox.setText({}, juce::dontSendNotification);
    deviceFieldLabel.setText(cuedeck::u8s(u8"Dispositivo físico"), juce::dontSendNotification);
  }

  updateChannelLimits();
}

void RoutingView::updateChannelLimits()
{
  const auto* slot = selectedSlot();
  int maxChannel = slot != nullptr && slot->channelCount > 0 ? slot->channelCount
                   : (endpointBox.getSelectedId() <= 1 ? 1 : 32);

  maxChannel = juce::jmax(1, maxChannel);
  for (auto* channel : { &leftChannel, &rightChannel })
  {
    const double current = channel->getValue();
    channel->setRange(1, maxChannel, 1);
    channel->setValue(juce::jlimit(1.0, (double) maxChannel, current), juce::dontSendNotification);
  }

  const auto& names = slot != nullptr ? slot->channelNames : juce::StringArray();
  if (names.size() > 0)
  {
    const int leftIdx = juce::jlimit(0, names.size() - 1, (int) leftChannel.getValue() - 1);
    const int rightIdx = juce::jlimit(0, names.size() - 1, (int) rightChannel.getValue() - 1);
    leftChannel.setTextValueSuffix(cuedeck::u8s(u8" · ") + names[leftIdx]);
    rightChannel.setTextValueSuffix(cuedeck::u8s(u8" · ") + names[rightIdx]);
  }
  else
  {
    leftChannel.setTextValueSuffix(cuedeck::u8s(u8" (E)"));
    rightChannel.setTextValueSuffix(cuedeck::u8s(u8" (D)"));
  }

  leftChannel.onValueChange = [this]
  {
    if (const auto* s = selectedSlot(); s != nullptr && s->channelNames.size() > 0)
    {
      const int idx = juce::jlimit(0, s->channelNames.size() - 1, (int) leftChannel.getValue() - 1);
      leftChannel.setTextValueSuffix(cuedeck::u8s(u8" · ") + s->channelNames[idx]);
    }
  };
  rightChannel.onValueChange = [this]
  {
    if (const auto* s = selectedSlot(); s != nullptr && s->channelNames.size() > 0)
    {
      const int idx = juce::jlimit(0, s->channelNames.size() - 1, (int) rightChannel.getValue() - 1);
      rightChannel.setTextValueSuffix(cuedeck::u8s(u8" · ") + s->channelNames[idx]);
    }
  };
}

juce::String RoutingView::deviceNameFromRouting(const juce::String& endpointId) const
{
  const auto migrated = cuedeck::persistence::migrateEndpointId(endpointId);
  for (const auto& route : outputRoutes)
  {
    if (cuedeck::persistence::migrateEndpointId(route.deviceEndpointId) != migrated
        && route.deviceEndpointId != endpointId)
      continue;
    if (route.deviceLabel.isNotEmpty() && ! route.deviceLabel.startsWith("dev."))
      return route.deviceLabel;
  }
  return {};
}

juce::String RoutingView::displayNameForSlot(const SlotHardwareInfo& slot) const
{
  if (slot.deviceName.isNotEmpty() && ! slot.deviceName.startsWith("dev."))
    return slot.deviceName;
  const auto fromRouting = deviceNameFromRouting(slot.id);
  if (fromRouting.isNotEmpty())
    return fromRouting;
  const int index = slot.id.fromFirstOccurrenceOf("dev.slot.", false, false).getIntValue();
  return cuedeck::u8s(u8"Slot ") + juce::String(index + 1)
         + cuedeck::u8s(u8" (sem dispositivo)");
}

juce::String RoutingView::endpointLabelFor(const juce::String& endpointId) const
{
  if (endpointId.isEmpty())
    return cuedeck::u8s(u8"Nenhum");
  if (const auto* slot = slotForEndpoint(endpointId))
    return displayNameForSlot(*slot);
  const auto fromRouting = deviceNameFromRouting(endpointId);
  if (fromRouting.isNotEmpty())
    return fromRouting;
  const auto migrated = cuedeck::persistence::migrateEndpointId(endpointId);
  if (migrated.startsWith("dev.slot."))
  {
    const int index = migrated.fromFirstOccurrenceOf("dev.slot.", false, false).getIntValue();
    return cuedeck::u8s(u8"Slot ") + juce::String(index + 1)
           + cuedeck::u8s(u8" (sem dispositivo)");
  }
  return cuedeck::u8s(u8"Nenhum");
}

bool RoutingView::isProtectedMonitorBus(const juce::String& busId,
                                        const std::vector<cuedeck::persistence::BusDefinition>& buses)
{
  if (busId == "bus.click" || busId == "bus.preview")
    return true;
  for (const auto& bus : buses)
    if (bus.id == busId
        && (bus.role.equalsIgnoreCase("Click") || bus.role.equalsIgnoreCase("Preview")))
      return true;
  return false;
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

  juce::StringArray parts;
  for (int ch : channels)
    parts.add(juce::String(ch + 1));

  if (channels.size() == 1)
    return parts[0];

  if (channels.size() == 2 && channels[0] == channels[1])
    return juce::String(channels[0] + 1) + cuedeck::u8s(u8" (mono)");

  const bool contiguous = [&]()
  {
    for (size_t i = 1; i < channels.size(); ++i)
      if (channels[i] != channels[i - 1] + 1)
        return false;
    return true;
  }();

  if (contiguous)
    return juce::String(channels.front() + 1) + " - " + juce::String(channels.back() + 1);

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
    const auto resolved = cuedeck::persistence::migrateEndpointId(route.deviceEndpointId);
    int endpoint = 1;
    for (int i = 0; i < (int) slotHardware.size(); ++i)
      if (slotHardware[(size_t) i].id == resolved
          || (route.deviceEndpointId == "dev.wasapi.default"
              && slotHardware[(size_t) i].isMaster
              && ! bus.role.equalsIgnoreCase("Click") && ! bus.role.equalsIgnoreCase("Preview")
              && bus.id != "bus.click" && bus.id != "bus.preview"))
      {
        endpoint = i + 2;
        break;
      }
    endpointBox.setSelectedId(endpoint, juce::dontSendNotification);
    if (! route.channels.empty())
      leftChannel.setValue(route.channels.front() + 1, juce::dontSendNotification);
    if (route.channels.size() > 1)
      rightChannel.setValue(route.channels[1] + 1, juce::dontSendNotification);
    else if (! route.channels.empty())
      rightChannel.setValue(route.channels.front() + 1, juce::dontSendNotification);
    break;
  }
  updateEndpointDependentUi();
  repaint();
}
}

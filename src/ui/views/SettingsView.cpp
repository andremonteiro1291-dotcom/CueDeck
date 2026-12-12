#include "ui/views/SettingsView.h"
#include "app/Localization.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"
#include "ui/UiRefreshGuard.h"
#include "ui/views/RoutingView.h"

namespace cuedeck::ui
{
juce::Font SettingsView::segoe(float height, int style)
{
  return juce::Font(juce::FontOptions("Segoe UI", height, style));
}

void SettingsView::setShowLockedHint(bool locked)
{
  structureLocked = locked;
  titleLabel.setText(locked
                       ? (cuedeck::tr("settings.title")
                          + cuedeck::u8s(u8" (Espetáculo — edição estrutural bloqueada)"))
                       : cuedeck::tr("settings.title"),
                     juce::dontSendNotification);

  const auto tip = locked ? cuedeck::u8s(u8"Bloqueado em Espetáculo") : juce::String();
  auto lockCtrl = [locked, tip](juce::Component& c)
  {
    c.setEnabled(! locked);
    if (auto* b = dynamic_cast<juce::Button*>(&c))
      b->setTooltip(tip);
    else if (auto* e = dynamic_cast<juce::TextEditor*>(&c))
      e->setTooltip(tip);
    else if (auto* box = dynamic_cast<juce::ComboBox*>(&c))
      box->setTooltip(tip);
  };

  // Edição de projecto / dispositivos — bloqueada. Export / preflight check / gravação ficam.
  lockCtrl(projectNameEditor);
  lockCtrl(openRecentButton);
  lockCtrl(restoreBackupButton);
  lockCtrl(relinkMediaButton);
  lockCtrl(captureSnapshotButton);
  lockCtrl(removeLastSnapshotButton);
  lockCtrl(pruneOrphansButton);
  lockCtrl(clearRecentButton);
  lockCtrl(resetDemoButton);
  lockCtrl(resetBlankButton);
  lockCtrl(sampleRateBox);
  lockCtrl(bufferBox);
  lockCtrl(stopFadeBox);
  for (auto& row : slotRows)
  {
    lockCtrl(row.enable);
    lockCtrl(row.device);
    lockCtrl(row.master);
  }
  lockCtrl(midiInputBox);
  lockCtrl(midiOutputBox);
  lockCtrl(midiLearnCommandBox);
  lockCtrl(midiLearnStartButton);
  lockCtrl(midiClockOutToggle);
  clockLossPolicyBox.setEnabled(false);
  lockCtrl(applyButton);
}

SettingsView::SettingsView()
{
  using namespace tokens;

  titleLabel.setFont(segoe(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  addAndMakeVisible(titleLabel);

  loadingLabel.setFont(segoe(12.0f));
  loadingLabel.setColour(juce::Label::textColourId, textSecondary);
  loadingLabel.setJustificationType(juce::Justification::centredLeft);
  loadingLabel.setInterceptsMouseClicks(false, false);
  loadingLabel.setVisible(false);
  addAndMakeVisible(loadingLabel);

  geralButton.setButtonText("Geral");
  audioButton.setButtonText(cuedeck::u8s(u8"Áudio"));
  midiButton.setButtonText("MIDI");
  remoteNavButton.setButtonText(cuedeck::u8s(u8"Remoto"));
  syncNavButton.setButtonText("Sync");
  atalhosNavButton.setButtonText(cuedeck::u8s(u8"Atalhos"));

  addAndMakeVisible(geralButton);
  addAndMakeVisible(audioButton);
  addAndMakeVisible(midiButton);
  addAndMakeVisible(remoteNavButton);
  addAndMakeVisible(syncNavButton);
  addAndMakeVisible(atalhosNavButton);
  shortcutsPanel.setVisible(false);
  shortcutsPanel.onBindingsChanged = [this]
  {
    if (onKeyBindingsChanged)
      onKeyBindingsChanged();
  };

  sectionHintLabel.setFont(segoe(12.0f));
  sectionHintLabel.setColour(juce::Label::textColourId, textSecondary);
  sectionHintLabel.setJustificationType(juce::Justification::topLeft);
  sectionHintLabel.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(sectionHintLabel);

  projectNameCaption.setFont(segoe(12.0f, juce::Font::bold));
  projectNameCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(projectNameCaption);
  languageCaption.setFont(segoe(12.0f, juce::Font::bold));
  languageCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(languageCaption);
  languageBox.setColour(juce::ComboBox::backgroundColourId, surface);
  languageBox.setColour(juce::ComboBox::textColourId, text);
  languageBox.onChange = [this]
  {
    const int id = languageBox.getSelectedId();
    if (id <= 0 || id > languageCodes.size())
      return;
    const auto code = languageCodes[id - 1];
    if (onUiLanguageChanged)
      onUiLanguageChanged(code);
  };
  addAndMakeVisible(languageBox);
  projectNameEditor.setMultiLine(false);
  projectNameEditor.setReturnKeyStartsNewLine(false);
  projectNameEditor.setFont(segoe(14.0f));
  projectNameEditor.setColour(juce::TextEditor::backgroundColourId, surface);
  projectNameEditor.setColour(juce::TextEditor::textColourId, text);
  projectNameEditor.setColour(juce::TextEditor::outlineColourId, border);
  projectNameEditor.setTooltip(cuedeck::u8s(u8"Nome mostrado na TopBar e no título da janela"));
  projectNameEditor.onReturnKey = [this]
  {
    if (onProjectNameChanged)
      onProjectNameChanged(projectNameEditor.getText().trim());
  };
  projectNameEditor.onFocusLost = [this]
  {
    if (onProjectNameChanged)
      onProjectNameChanged(projectNameEditor.getText().trim());
  };
  addAndMakeVisible(projectNameEditor);

  recentCaption.setText(cuedeck::u8s(u8"Projectos recentes (nesta máquina)"), juce::dontSendNotification);
  recentCaption.setFont(segoe(12.0f, juce::Font::bold));
  recentCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(recentCaption);
  addAndMakeVisible(recentBox);
  openRecentButton.setColour(juce::TextButton::buttonColourId, surface);
  openRecentButton.setColour(juce::TextButton::textColourOffId, text);
  openRecentButton.setTooltip(cuedeck::u8s(u8"Abre o projecto mais recente desta máquina (bloqueado em Espetáculo)"));
  openRecentButton.onClick = [this]
  {
    const int id = recentBox.getSelectedId();
    if (id <= 0 || id > recentPaths.size())
      return;
    if (onOpenRecentProject)
      onOpenRecentProject(juce::File(recentPaths[id - 1]));
  };
  addAndMakeVisible(openRecentButton);
  clearRecentButton.setColour(juce::TextButton::buttonColourId, surface);
  clearRecentButton.setColour(juce::TextButton::textColourOffId, text);
  clearRecentButton.setTooltip(cuedeck::u8s(u8"Limpa a lista de recentes nesta máquina — não apaga ficheiros .cuedeck"));
  clearRecentButton.onClick = [this]
  {
    if (onClearRecentProjects)
      onClearRecentProjects();
  };
  addAndMakeVisible(clearRecentButton);
  resetDemoButton.setColour(juce::TextButton::buttonColourId, surface);
  resetDemoButton.setColour(juce::TextButton::textColourOffId, text);
  resetDemoButton.setTooltip(cuedeck::u8s(u8"Recarrega o projecto demo em memória — não apaga ficheiros no disco"));
  resetDemoButton.onClick = [this]
  {
    if (onResetDemoProject)
      onResetDemoProject();
  };
  addAndMakeVisible(resetDemoButton);
  resetBlankButton.setColour(juce::TextButton::buttonColourId, surface);
  resetBlankButton.setColour(juce::TextButton::textColourOffId, text);
  resetBlankButton.setTooltip(cuedeck::u8s(u8"Novo projecto em branco em memória — não apaga ficheiros no disco"));
  resetBlankButton.onClick = [this]
  {
    if (onResetBlankProject)
      onResetBlankProject();
  };
  addAndMakeVisible(resetBlankButton);
  exportDiagButton.setColour(juce::TextButton::buttonColourId, accent);
  exportDiagButton.setColour(juce::TextButton::textColourOffId, background);
  exportDiagButton.setTooltip(cuedeck::u8s(u8"Markdown em Documentos/CueDeck — só local, sem telemetria; não substitui Guardar o .cuedeck"));
  exportDiagButton.onClick = [this]
  {
    if (onExportDiagnostic)
      onExportDiagnostic();
  };
  addAndMakeVisible(exportDiagButton);
  exportCueSheetButton.setColour(juce::TextButton::buttonColourId, surface);
  exportCueSheetButton.setColour(juce::TextButton::textColourOffId, text);
  exportCueSheetButton.setTooltip(
      cuedeck::u8s(u8"TSV da lista de cues (+ clipboard) — não substitui Guardar o projecto .cuedeck"));
  exportCueSheetButton.onClick = [this]
  {
    if (onExportCueSheet)
      onExportCueSheet();
  };
  addAndMakeVisible(exportCueSheetButton);
  exportMidiMapButton.setColour(juce::TextButton::buttonColourId, surface);
  exportMidiMapButton.setColour(juce::TextButton::textColourOffId, text);
  exportMidiMapButton.setTooltip(
      cuedeck::u8s(u8"TSV dos bindings MIDI Learn (+ clipboard) — note/cc/armStandby; não é SysEx"));
  exportMidiMapButton.onClick = [this]
  {
    if (onExportMidiMap)
      onExportMidiMap();
  };
  addAndMakeVisible(exportMidiMapButton);
  autoSaveToggle.setTooltip(cuedeck::u8s(
    u8"Guarda o .cuedeck automaticamente quando há alterações. Por omissão: só manual."));
  autoSaveToggle.onClick = [this]
  {
    autoSaveIntervalBox.setEnabled(autoSaveToggle.getToggleState());
    if (onAutoSaveEnabledChanged)
      onAutoSaveEnabledChanged(autoSaveToggle.getToggleState());
  };
  addAndMakeVisible(autoSaveToggle);
  autoSaveIntervalCaption.setText(cuedeck::u8s(u8"Intervalo (min)"), juce::dontSendNotification);
  autoSaveIntervalCaption.setFont(segoe(12.0f));
  autoSaveIntervalCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(autoSaveIntervalCaption);
  autoSaveIntervalBox.addItem("1", 1);
  autoSaveIntervalBox.addItem("2", 2);
  autoSaveIntervalBox.addItem("5", 5);
  autoSaveIntervalBox.addItem("10", 10);
  autoSaveIntervalBox.addItem("15", 15);
  autoSaveIntervalBox.addItem("30", 30);
  autoSaveIntervalBox.setSelectedId(5, juce::dontSendNotification);
  autoSaveIntervalBox.onChange = [this]
  {
    if (onAutoSaveIntervalChanged)
      onAutoSaveIntervalChanged(autoSaveIntervalBox.getSelectedId());
  };
  addAndMakeVisible(autoSaveIntervalBox);
  mediaIngestCaption.setText(cuedeck::u8s(u8"Ficheiros de media"), juce::dontSendNotification);
  mediaIngestCaption.setFont(segoe(12.0f));
  mediaIngestCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(mediaIngestCaption);
  mediaIngestBox.addItem(cuedeck::u8s(u8"Ligar (caminho absoluto)"), 1);
  mediaIngestBox.addItem(cuedeck::u8s(u8"Copiar para o projecto"), 2);
  mediaIngestBox.addItem(cuedeck::u8s(u8"Mover para o projecto"), 3);
  mediaIngestBox.setSelectedId(1, juce::dontSendNotification);
  mediaIngestBox.setTooltip(cuedeck::u8s(
      u8"Por defeito usa o caminho absoluto do ficheiro (qualquer pasta ou disco). "
      u8"Copiar/mover traz o ficheiro para a pasta media do projecto."));
  mediaIngestBox.onChange = [this]
  {
    if (! onMediaIngestModeChanged)
      return;
    switch (mediaIngestBox.getSelectedId())
    {
      case 2: onMediaIngestModeChanged("copy"); break;
      case 3: onMediaIngestModeChanged("move"); break;
      default: onMediaIngestModeChanged("link"); break;
    }
  };
  addAndMakeVisible(mediaIngestBox);
  copyProjectPathButton.setColour(juce::TextButton::buttonColourId, surface);
  copyProjectPathButton.setColour(juce::TextButton::textColourOffId, text);
  copyProjectPathButton.setTooltip(cuedeck::u8s(
      u8"Copia o caminho absoluto do .cuedeck para a área de transferência - não guarda o projecto"));
  copyProjectPathButton.onClick = [this]
  {
    if (onCopyProjectPath)
      onCopyProjectPath();
  };
  addAndMakeVisible(copyProjectPathButton);
  restoreBackupButton.setColour(juce::TextButton::buttonColourId, surface);
  restoreBackupButton.setColour(juce::TextButton::textColourOffId, text);
  restoreBackupButton.setTooltip(cuedeck::u8s(u8"Restaurar o .bak mais recente do projecto actual (bloqueado em Espetáculo)"));
  restoreBackupButton.onClick = [this]
  {
    if (onRestoreBackup)
      onRestoreBackup();
  };
  addAndMakeVisible(restoreBackupButton);
  relinkMediaButton.setColour(juce::TextButton::buttonColourId, surface);
  relinkMediaButton.setColour(juce::TextButton::textColourOffId, text);
  relinkMediaButton.setTooltip(cuedeck::u8s(u8"Religar pelo mesmo nome de ficheiro numa pasta (Cancelar = só assets/demo); bloqueado em Espetáculo"));
  relinkMediaButton.onClick = [this]
  {
    if (onRelinkMedia)
      onRelinkMedia();
  };
  addAndMakeVisible(relinkMediaButton);
  captureSnapshotButton.setColour(juce::TextButton::buttonColourId, surface);
  captureSnapshotButton.setColour(juce::TextButton::textColourOffId, text);
  captureSnapshotButton.setTooltip(cuedeck::u8s(u8"Captura só gains de bus — sem inserts VST3 (ver Mixer) (bloqueado em Espetáculo)"));
  captureSnapshotButton.onClick = [this]
  {
    if (onCaptureSnapshot)
      onCaptureSnapshot();
  };
  addAndMakeVisible(captureSnapshotButton);
  removeLastSnapshotButton.setColour(juce::TextButton::buttonColourId, surface);
  removeLastSnapshotButton.setColour(juce::TextButton::textColourOffId, text);
  removeLastSnapshotButton.setTooltip(cuedeck::u8s(u8"Remove o último snapshot capturado (só gains de bus)"));
  removeLastSnapshotButton.onClick = [this]
  {
    if (onRemoveLastSnapshot)
      onRemoveLastSnapshot();
  };
  addAndMakeVisible(removeLastSnapshotButton);
  snapshotCountLabel.setFont(segoe(12.0f));
  snapshotCountLabel.setColour(juce::Label::textColourId, textSecondary);
  snapshotCountLabel.setText(cuedeck::u8s(u8"Snapshots: 0"), juce::dontSendNotification);
  snapshotCountLabel.setTooltip(cuedeck::u8s(u8"Contagem de snapshots no projecto (só gains de bus)"));
  addAndMakeVisible(snapshotCountLabel);
  pruneOrphansButton.setColour(juce::TextButton::buttonColourId, surface);
  pruneOrphansButton.setColour(juce::TextButton::textColourOffId, text);
  pruneOrphansButton.setTooltip(cuedeck::u8s(
      u8"Remove referências a cues inexistentes em Group/Playlist — bloqueado em Espetáculo; não apaga snapshots"));
  pruneOrphansButton.onClick = [this]
  {
    if (onPruneOrphanChildren)
      onPruneOrphanChildren();
  };
  addAndMakeVisible(pruneOrphansButton);
  geralButton.onClick = [this] { selectSection(Section::Geral); };
  audioButton.onClick = [this] { selectSection(Section::Audio); };
  midiButton.onClick = [this] { selectSection(Section::Midi); };
  remoteNavButton.onClick = [this] { selectSection(Section::Remoto); };
  syncNavButton.onClick = [this] { selectSection(Section::Sync); };
  atalhosNavButton.onClick = [this] { selectSection(Section::Atalhos); };

  sampleRateCaption.setText(cuedeck::u8s(u8"Taxa de amostragem"), juce::dontSendNotification);
  sampleRateCaption.setFont(segoe(12.0f));
  sampleRateCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(sampleRateCaption);

  sampleRateBox.addItem("44.1 kHz", 44100);
  sampleRateBox.addItem("48 kHz", 48000);
  sampleRateBox.addItem("96 kHz", 96000);
  sampleRateBox.setSelectedId(48000, juce::dontSendNotification);
  sampleRateBox.setTooltip(cuedeck::u8s(u8"Taxa de amostragem do motor de áudio (não altera ficheiros gravados)"));
  addAndMakeVisible(sampleRateBox);

  bufferCaption.setText(cuedeck::u8s(u8"Buffer (samples)"), juce::dontSendNotification);
  bufferCaption.setFont(segoe(12.0f));
  bufferCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(bufferCaption);

  bufferBox.addItem("64 samples", 64);
  bufferBox.addItem("128 samples", 128);
  bufferBox.addItem("256 samples", 256);
  bufferBox.addItem("512 samples", 512);
  bufferBox.addItem("1024 samples", 1024);
  bufferBox.setSelectedId(256, juce::dontSendNotification);
  bufferBox.setTooltip(cuedeck::u8s(u8"Tamanho do buffer de áudio (menor = menos latência, mais risco de xruns). Inserts VST3: Mixer."));
  addAndMakeVisible(bufferBox);

  stopFadeCaption.setText(cuedeck::u8s(u8"Fade do Stop All"), juce::dontSendNotification);
  stopFadeCaption.setFont(segoe(12.0f));
  stopFadeCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(stopFadeCaption);
  stopFadeBox.addItem("50 ms", 50);
  stopFadeBox.addItem("100 ms", 100);
  stopFadeBox.addItem("250 ms", 250);
  stopFadeBox.addItem("500 ms", 500);
  stopFadeBox.addItem("1000 ms", 1000);
  stopFadeBox.setSelectedId(100, juce::dontSendNotification);
  addAndMakeVisible(stopFadeBox);

  clockNote.setText(cuedeck::u8s(u8"Dois relógios independentes não estão sincronizados à amostra."),
                    juce::dontSendNotification);
  clockNote.setFont(segoe(12.0f));
  clockNote.setColour(juce::Label::textColourId, textSecondary);
  clockNote.setJustificationType(juce::Justification::centredLeft);
  clockNote.setMinimumHorizontalScale(0.7f);
  addAndMakeVisible(clockNote);

  secondaryStatusLabel.setFont(segoe(12.0f));
  secondaryStatusLabel.setColour(juce::Label::textColourId, text);
  secondaryStatusLabel.setJustificationType(juce::Justification::centredLeft);
  secondaryStatusLabel.setMinimumHorizontalScale(0.65f);
  secondaryStatusLabel.setText(cuedeck::u8s(u8"Satélites: sem estado."), juce::dontSendNotification);
  addAndMakeVisible(secondaryStatusLabel);

  routingOutputsCaption.setText(cuedeck::u8s(u8"Patch de saídas (masters → canais)"),
                                juce::dontSendNotification);
  routingOutputsCaption.setFont(segoe(12.0f, juce::Font::bold));
  routingOutputsCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(routingOutputsCaption);

  midiMapNote.setText(cuedeck::u8s(u8"MIDI: Note On 36=GO, 37=Stop, 38=Panic, 39=Pause, 40=avançar standby. Velocity 0 não dispara."),
                      juce::dontSendNotification);
  midiMapNote.setFont(segoe(12.0f));
  midiMapNote.setColour(juce::Label::textColourId, textSecondary);
  midiMapNote.setJustificationType(juce::Justification::centredLeft);
  midiMapNote.setMinimumHorizontalScale(0.6f);
  addAndMakeVisible(midiMapNote);

  oscStatusLabel.setFont(segoe(11.0f));
  oscStatusLabel.setColour(juce::Label::textColourId, warning);
  oscStatusLabel.setJustificationType(juce::Justification::centredLeft);
  oscStatusLabel.setMinimumHorizontalScale(0.6f);
  oscStatusLabel.setTooltip(cuedeck::u8s(u8"Stub — sem servidor de porto; cues OscSend avançam sem rede."));
  oscStatusLabel.setText(cuedeck::u8s(u8"OSC: não implementado neste marco (ver docs/research/praticas-osc.md)."),
                         juce::dontSendNotification);
  addAndMakeVisible(oscStatusLabel);

  remoteCaption.setText(cuedeck::u8s(u8"Controlo remoto"), juce::dontSendNotification);
  remoteCaption.setFont(segoe(12.0f, juce::Font::bold));
  remoteCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(remoteCaption);

  failoverNoteLabel.setText(cuedeck::u8s(u8"Reserva 2.º PC (LAN TCP — MVP)"),
                            juce::dontSendNotification);
  failoverNoteLabel.setFont(segoe(12.0f, juce::Font::bold));
  failoverNoteLabel.setColour(juce::Label::textColourId, text);
  failoverNoteLabel.setJustificationType(juce::Justification::centredLeft);
  failoverNoteLabel.setTooltip(cuedeck::u8s(
      u8"Principal escuta; Reserva liga. Mirror GO/Stop/PANIC. Sem compensação de clock."));
  addAndMakeVisible(failoverNoteLabel);
  failoverRoleBox.addItem(cuedeck::u8s(u8"Desligado"), 1);
  failoverRoleBox.addItem(cuedeck::u8s(u8"Principal"), 2);
  failoverRoleBox.addItem(cuedeck::u8s(u8"Reserva"), 3);
  failoverRoleBox.setSelectedId(1, juce::dontSendNotification);
  addAndMakeVisible(failoverRoleBox);
  failoverHostEditor.setText("127.0.0.1");
  failoverHostEditor.setTooltip(cuedeck::u8s(u8"Host do Principal (só Reserva)"));
  addAndMakeVisible(failoverHostEditor);
  failoverPortBox.addItem("17891", 17891);
  failoverPortBox.addItem("17892", 17892);
  failoverPortBox.setSelectedId(17891, juce::dontSendNotification);
  addAndMakeVisible(failoverPortBox);
  failoverApplyButton.setColour(juce::TextButton::buttonColourId, surface);
  failoverApplyButton.onClick = [this]
  {
    if (! onFailoverApply)
      return;
    juce::String role = "off";
    if (failoverRoleBox.getSelectedId() == 2)
      role = "principal";
    else if (failoverRoleBox.getSelectedId() == 3)
      role = "reserva";
    onFailoverApply(role, failoverHostEditor.getText().trim(), failoverPortBox.getSelectedId());
  };
  addAndMakeVisible(failoverApplyButton);
  failoverTakeoverButton.setColour(juce::TextButton::buttonColourId, surface);
  failoverTakeoverButton.onClick = [this]
  {
    if (onFailoverTakeover)
      onFailoverTakeover();
  };
  addAndMakeVisible(failoverTakeoverButton);
  failoverStatusLabel.setFont(segoe(12.0f));
  failoverStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  failoverStatusLabel.setText(cuedeck::u8s(u8"Reserva 2.º PC: desligado"), juce::dontSendNotification);
  addAndMakeVisible(failoverStatusLabel);

  remoteEnableToggle.setColour(juce::ToggleButton::textColourId, text);
  remoteEnableToggle.onClick = [this]
  {
    if (onRemoteControlEnabledChanged)
      onRemoteControlEnabledChanged(remoteEnableToggle.getToggleState());
  };
  addAndMakeVisible(remoteEnableToggle);

  remoteIpCaption.setText(cuedeck::u8s(u8"Interface / IP (bind e QR)"), juce::dontSendNotification);
  remoteIpCaption.setFont(segoe(12.0f));
  remoteIpCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(remoteIpCaption);

  remoteIpBox.setTextWhenNothingSelected(cuedeck::u8s(u8"Escolher IP"));
  remoteIpBox.onChange = [this]
  {
    const int idx = remoteIpBox.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow(idx, remoteIpAddresses.size()))
      return;
    if (onRemoteControlBindAddressChanged)
      onRemoteControlBindAddressChanged(remoteIpAddresses[idx]);
  };
  addAndMakeVisible(remoteIpBox);

  remoteUrlLabel.setFont(segoe(12.0f));
  remoteUrlLabel.setColour(juce::Label::textColourId, text);
  remoteUrlLabel.setJustificationType(juce::Justification::centredLeft);
  remoteUrlLabel.setMinimumHorizontalScale(0.45f);
  remoteUrlLabel.setText(cuedeck::u8s(u8"URL: —"), juce::dontSendNotification);
  addAndMakeVisible(remoteUrlLabel);

  remoteStatusLabel.setFont(segoe(11.0f));
  remoteStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  remoteStatusLabel.setJustificationType(juce::Justification::centredLeft);
  remoteStatusLabel.setMinimumHorizontalScale(0.55f);
  remoteStatusLabel.setText(cuedeck::u8s(u8"Servidor parado (não escuta)."), juce::dontSendNotification);
  addAndMakeVisible(remoteStatusLabel);

  remoteClientsLabel.setFont(segoe(12.0f));
  remoteClientsLabel.setColour(juce::Label::textColourId, text);
  remoteClientsLabel.setJustificationType(juce::Justification::centredLeft);
  remoteClientsLabel.setText(cuedeck::u8s(u8"Clientes ligados: 0"), juce::dontSendNotification);
  addAndMakeVisible(remoteClientsLabel);

  remoteClientsBox.setTextWhenNothingSelected(cuedeck::u8s(u8"Nenhum cliente"));
  addAndMakeVisible(remoteClientsBox);

  remoteBlockButton.onClick = [this]
  {
    const int idx = remoteClientsBox.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow(idx, remoteClientIps.size()))
      return;
    if (onRemoteControlBlockClient)
      onRemoteControlBlockClient(remoteClientIps[idx]);
  };
  addAndMakeVisible(remoteBlockButton);

  remoteUnblockButton.onClick = [this]
  {
    const int idx = remoteClientsBox.getSelectedItemIndex();
    if (! juce::isPositiveAndBelow(idx, remoteClientIps.size()))
      return;
    if (onRemoteControlUnblockClient)
      onRemoteControlUnblockClient(remoteClientIps[idx]);
  };
  addAndMakeVisible(remoteUnblockButton);

  remoteRegenTokenButton.setTooltip(cuedeck::u8s(
    u8"Gera um novo token no URL. O QR e links anteriores deixam de abrir o painel (404)."));
  remoteRegenTokenButton.onClick = [this]
  {
    if (onRemoteControlRegenerateToken)
      onRemoteControlRegenerateToken();
  };
  addAndMakeVisible(remoteRegenTokenButton);

  remoteSecurityNote.setFont(segoe(11.0f));
  remoteSecurityNote.setColour(juce::Label::textColourId, warning);
  remoteSecurityNote.setJustificationType(juce::Justification::centredLeft);
  remoteSecurityNote.setMinimumHorizontalScale(0.55f);
  remoteSecurityNote.setText(cuedeck::u8s(
    u8"O QR contém um link secreto. Pedidos ao IP sem o token recebem 404. Quem tiver o link completo controla o transporte."),
    juce::dontSendNotification);
  addAndMakeVisible(remoteSecurityNote);

  remoteQrImage.setImagePlacement(juce::RectanglePlacement::centred);
  addAndMakeVisible(remoteQrImage);
  remoteQrHintLabel.setFont(segoe(11.0f));
  remoteQrHintLabel.setColour(juce::Label::textColourId, textSecondary);
  remoteQrHintLabel.setJustificationType(juce::Justification::centredLeft);
  remoteQrHintLabel.setMinimumHorizontalScale(0.55f);
  remoteQrHintLabel.setText(cuedeck::u8s(u8"Active o servidor para gerar o QR."),
                            juce::dontSendNotification);
  addAndMakeVisible(remoteQrHintLabel);

  midiInputCaption.setText(cuedeck::u8s(u8"Entrada MIDI"), juce::dontSendNotification);
  midiInputCaption.setFont(segoe(12.0f));
  midiInputCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(midiInputCaption);

  midiInputBox.setTextWhenNothingSelected(cuedeck::u8s(u8"Nenhuma entrada"));
  addAndMakeVisible(midiInputBox);

  midiOutputCaption.setText(cuedeck::u8s(u8"Saída MIDI (feedback)"), juce::dontSendNotification);
  midiOutputCaption.setFont(segoe(12.0f));
  midiOutputCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(midiOutputCaption);

  midiOutputBox.setTextWhenNothingSelected(cuedeck::u8s(u8"Nenhuma saída"));
  addAndMakeVisible(midiOutputBox);

  midiInputStatusLabel.setFont(segoe(12.0f));
  midiInputStatusLabel.setColour(juce::Label::textColourId, text);
  midiInputStatusLabel.setJustificationType(juce::Justification::centredLeft);
  midiInputStatusLabel.setMinimumHorizontalScale(0.65f);
  midiInputStatusLabel.setText(cuedeck::u8s(u8"MIDI: sem estado."), juce::dontSendNotification);
  addAndMakeVisible(midiInputStatusLabel);

  midiLearnCaption.setText(cuedeck::u8s(u8"MIDI Learn"), juce::dontSendNotification);
  midiLearnCaption.setFont(segoe(12.0f));
  midiLearnCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(midiLearnCaption);

  midiLearnCommandBox.addItem("GO", 1);
  midiLearnCommandBox.addItem("Stop", 2);
  midiLearnCommandBox.addItem("Panic", 3);
  midiLearnCommandBox.addItem("Pause", 4);
  midiLearnCommandBox.addItem(cuedeck::u8s(u8"Armar standby"), 5);
  midiLearnCommandBox.setSelectedId(1, juce::dontSendNotification);
  addAndMakeVisible(midiLearnCommandBox);

  midiLearnStartButton.setColour(juce::TextButton::buttonColourId, surface);
  midiLearnStartButton.setColour(juce::TextButton::textColourOffId, text);
  midiLearnCancelButton.setColour(juce::TextButton::buttonColourId, surface);
  midiLearnCancelButton.setColour(juce::TextButton::textColourOffId, text);
  midiLearnStartButton.setTooltip(cuedeck::u8s(u8"Armar Learn — próximo note/cc MIDI (bloqueado em Espetáculo)"));
  midiLearnCancelButton.setTooltip(cuedeck::u8s(u8"Cancelar Learn activo"));
  midiLearnStartButton.onClick = [this]
  {
    if (onMidiLearnStart)
      onMidiLearnStart(getMidiLearnCommandId());
  };
  midiLearnCancelButton.onClick = [this]
  {
    if (onMidiLearnCancel)
      onMidiLearnCancel();
  };
  addAndMakeVisible(midiLearnStartButton);
  addAndMakeVisible(midiLearnCancelButton);

  midiLearnStatusLabel.setFont(segoe(12.0f));
  midiLearnStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  midiLearnStatusLabel.setJustificationType(juce::Justification::centredLeft);
  midiLearnStatusLabel.setMinimumHorizontalScale(0.65f);
  midiLearnStatusLabel.setText(cuedeck::u8s(u8"MIDI Learn: inactivo."), juce::dontSendNotification);
  addAndMakeVisible(midiLearnStatusLabel);

  midiClockStatusLabel.setFont(segoe(12.0f));
  midiClockStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  midiClockStatusLabel.setJustificationType(juce::Justification::centredLeft);
  midiClockStatusLabel.setMinimumHorizontalScale(0.6f);
  midiClockStatusLabel.setText(cuedeck::u8s(u8"MIDI Clock: parado (não comanda o áudio)"),
                               juce::dontSendNotification);
  addAndMakeVisible(midiClockStatusLabel);

  midiClockOutToggle.setClickingTogglesState(true);
  midiClockOutToggle.setToggleState(false, juce::dontSendNotification);
  midiClockOutToggle.setColour(juce::ToggleButton::textColourId, textSecondary);
  midiClockOutToggle.setTooltip(cuedeck::u8s(
      u8"Activa MIDI Clock OUT sintético — não sincroniza o áudio (bloqueado em Espetáculo)"));
  addAndMakeVisible(midiClockOutToggle);

  midiClockOutStartButton.setColour(juce::TextButton::buttonColourId, surface);
  midiClockOutStartButton.setColour(juce::TextButton::textColourOffId, text);
  midiClockOutContinueButton.setColour(juce::TextButton::buttonColourId, surface);
  midiClockOutContinueButton.setColour(juce::TextButton::textColourOffId, text);
  midiClockOutStopButton.setColour(juce::TextButton::buttonColourId, surface);
  midiClockOutStopButton.setColour(juce::TextButton::textColourOffId, text);
  midiClockOutStartButton.setTooltip(cuedeck::u8s(u8"MIDI Clock Start sintético (não é LTC/MTC HW)"));
  midiClockOutContinueButton.setTooltip(cuedeck::u8s(u8"MIDI Clock Continue sintético"));
  midiClockOutStopButton.setTooltip(cuedeck::u8s(u8"MIDI Clock Stop sintético"));
  midiClockOutStartButton.onClick = [this]
  {
    if (onMidiClockOutStart)
      onMidiClockOutStart();
  };
  midiClockOutContinueButton.onClick = [this]
  {
    if (onMidiClockOutContinue)
      onMidiClockOutContinue();
  };
  midiClockOutStopButton.onClick = [this]
  {
    if (onMidiClockOutStop)
      onMidiClockOutStop();
  };
  addAndMakeVisible(midiClockOutStartButton);
  addAndMakeVisible(midiClockOutContinueButton);
  addAndMakeVisible(midiClockOutStopButton);

  mtcStatusLabel.setFont(segoe(12.0f));
  mtcStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  mtcStatusLabel.setJustificationType(juce::Justification::centredLeft);
  mtcStatusLabel.setMinimumHorizontalScale(0.6f);
  mtcStatusLabel.setText(cuedeck::u8s(u8"MTC: à espera de quarter-frames (sintético; não é hardware)."),
                         juce::dontSendNotification);
  addAndMakeVisible(mtcStatusLabel);

  preflightToggle.setButtonText(cuedeck::u8s(u8"Preflight check"));
  preflightToggle.setWantsKeyboardFocus(false);
  preflightToggle.setMouseClickGrabsKeyboardFocus(false);
  preflightToggle.setClickingTogglesState(true);
  preflightToggle.setToggleState(preflightOpen, juce::dontSendNotification);
  preflightToggle.setColour(juce::TextButton::buttonColourId, surface);
  preflightToggle.setColour(juce::TextButton::buttonOnColourId, surface);
  preflightToggle.setColour(juce::TextButton::textColourOffId, textSecondary);
  preflightToggle.setColour(juce::TextButton::textColourOnId, text);
  preflightToggle.onClick = [this]
  {
    preflightOpen = preflightToggle.getToggleState();
    updateSectionVisibility();
    resized();
  };
  addAndMakeVisible(preflightToggle);
  jumpPreflightCueButton.setColour(juce::TextButton::buttonColourId, surface);
  jumpPreflightCueButton.setColour(juce::TextButton::textColourOffId, text);
  jumpPreflightCueButton.setWantsKeyboardFocus(false);
  jumpPreflightCueButton.setMouseClickGrabsKeyboardFocus(false);
  jumpPreflightCueButton.setTooltip(
      cuedeck::u8s(u8"Salta para a primeira cue referida num aviso do preflight check (inactivo sem cueId)"));
  jumpPreflightCueButton.onClick = [this]
  {
    if (onJumpFirstPreflightCue)
      onJumpFirstPreflightCue();
  };
  addAndMakeVisible(jumpPreflightCueButton);

  preflightBody.setText(cuedeck::u8s(u8"Preflight check: sem avisos."), juce::dontSendNotification);
  preflightBody.setFont(segoe(12.0f));
  preflightBody.setColour(juce::Label::textColourId, textSecondary);
  preflightBody.setJustificationType(juce::Justification::topLeft);
  preflightBody.setMinimumHorizontalScale(0.7f);
  preflightBody.setInterceptsMouseClicks(false, false);
  addAndMakeVisible(preflightBody);

  masterRecordCaption.setText(cuedeck::u8s(u8"Gravação do master (PA)"), juce::dontSendNotification);
  masterRecordCaption.setFont(segoe(12.0f, juce::Font::bold));
  masterRecordCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(masterRecordCaption);

  masterRecordStatusLabel.setFont(segoe(12.0f));
  masterRecordStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  masterRecordStatusLabel.setJustificationType(juce::Justification::centredLeft);
  masterRecordStatusLabel.setMinimumHorizontalScale(0.65f);
  masterRecordStatusLabel.setText(cuedeck::u8s(u8"Sem gravação."), juce::dontSendNotification);
  addAndMakeVisible(masterRecordStatusLabel);

  startMasterRecordButton.setColour(juce::TextButton::buttonColourId, surface);
  startMasterRecordButton.setColour(juce::TextButton::textColourOffId, text);
  stopMasterRecordButton.setColour(juce::TextButton::buttonColourId, surface);
  stopMasterRecordButton.setColour(juce::TextButton::textColourOffId, text);
  cancelMasterRecordButton.setColour(juce::TextButton::buttonColourId, surface);
  cancelMasterRecordButton.setColour(juce::TextButton::textColourOffId, text);
  startMasterRecordButton.setTooltip(cuedeck::u8s(u8"Gravar master PA para WAV (software; não é certificação de interface)"));
  stopMasterRecordButton.setTooltip(cuedeck::u8s(u8"Parar e fechar a gravação master"));
  cancelMasterRecordButton.setTooltip(cuedeck::u8s(u8"Cancelar gravação sem guardar o ficheiro"));
  addAndMakeVisible(startMasterRecordButton);
  addAndMakeVisible(stopMasterRecordButton);
  addAndMakeVisible(cancelMasterRecordButton);
  startMasterRecordButton.onClick = [this]
  {
    if (onStartMasterRecording)
      onStartMasterRecording();
  };
  stopMasterRecordButton.onClick = [this]
  {
    if (onStopMasterRecording)
      onStopMasterRecording();
  };
  cancelMasterRecordButton.onClick = [this]
  {
    if (onCancelMasterRecording)
      onCancelMasterRecording();
  };

  testToneCaption.setText(cuedeck::u8s(u8"Tom de teste (Ensaio → master)"), juce::dontSendNotification);
  testToneCaption.setFont(segoe(12.0f, juce::Font::bold));
  testToneCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(testToneCaption);
  testToneStatusLabel.setFont(segoe(12.0f));
  testToneStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  testToneStatusLabel.setText(cuedeck::u8s(u8"Parado."), juce::dontSendNotification);
  addAndMakeVisible(testToneStatusLabel);
  testToneKindBox.addItem(cuedeck::u8s(u8"Seno 1 kHz"), 1);
  testToneKindBox.addItem(cuedeck::u8s(u8"Ruído rosa"), 2);
  testToneKindBox.setSelectedId(1, juce::dontSendNotification);
  testToneKindBox.setTooltip(cuedeck::u8s(u8"Tipo de sinal — sai no dispositivo master"));
  addAndMakeVisible(testToneKindBox);
  testToneGainBox.addItem("-24 dB", 24);
  testToneGainBox.addItem("-18 dB", 18);
  testToneGainBox.addItem("-12 dB", 12);
  testToneGainBox.addItem("-6 dB", 6);
  testToneGainBox.setSelectedId(18, juce::dontSendNotification);
  testToneGainBox.setTooltip(cuedeck::u8s(u8"Ganho baixo por segurança"));
  addAndMakeVisible(testToneGainBox);
  testToneChannelBox.addItem(cuedeck::u8s(u8"L+R (master)"), 1);
  testToneChannelBox.addItem(cuedeck::u8s(u8"Só L"), 2);
  testToneChannelBox.addItem(cuedeck::u8s(u8"Só R"), 3);
  testToneChannelBox.setSelectedId(1, juce::dontSendNotification);
  testToneChannelBox.setTooltip(cuedeck::u8s(u8"Canais do dispositivo master"));
  addAndMakeVisible(testToneChannelBox);
  testToneStartButton.setColour(juce::TextButton::buttonColourId, surface);
  testToneStartButton.setColour(juce::TextButton::textColourOffId, text);
  testToneStopButton.setColour(juce::TextButton::buttonColourId, surface);
  testToneStopButton.setColour(juce::TextButton::textColourOffId, text);
  addAndMakeVisible(testToneStartButton);
  addAndMakeVisible(testToneStopButton);
  auto fireTestTone = [this](bool start)
  {
    if (! onTestToneChanged)
      return;
    const auto kind = testToneKindBox.getSelectedId() == 2 ? juce::String("pink") : juce::String("sine");
    const double gainDb = -(double) juce::jmax(1, testToneGainBox.getSelectedId());
    juce::String channel = "both";
    if (testToneChannelBox.getSelectedId() == 2)
      channel = "left";
    else if (testToneChannelBox.getSelectedId() == 3)
      channel = "right";
    onTestToneChanged(start, kind + "|" + channel, gainDb);
  };
  testToneStartButton.onClick = [fireTestTone] { fireTestTone(true); };
  testToneStopButton.onClick = [fireTestTone] { fireTestTone(false); };

  devicesCaption.setText(cuedeck::u8s(u8"Dispositivos de áudio (até 4)"), juce::dontSendNotification);
  devicesCaption.setFont(segoe(12.0f, juce::Font::bold));
  devicesCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(devicesCaption);

  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    auto& row = slotRows[(size_t) i];
    row.enable.setColour(juce::ToggleButton::textColourId, text);
    row.master.setColour(juce::ToggleButton::textColourId, text);
    row.device.setColour(juce::ComboBox::backgroundColourId, surface);
    row.device.setColour(juce::ComboBox::textColourId, text);
    row.status.setFont(segoe(11.0f));
    row.status.setColour(juce::Label::textColourId, textSecondary);
    row.status.setMinimumHorizontalScale(0.65f);
    row.status.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(row.enable);
    addAndMakeVisible(row.device);
    addAndMakeVisible(row.master);
    addAndMakeVisible(row.status);
  }

  syncCaption.setText(cuedeck::u8s(u8"Sincronização"), juce::dontSendNotification);
  syncCaption.setFont(segoe(12.0f, juce::Font::bold));
  syncCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(syncCaption);

  syncSourceCaption.setText(cuedeck::u8s(u8"Fonte"), juce::dontSendNotification);
  syncSourceCaption.setFont(segoe(11.0f));
  syncSourceCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(syncSourceCaption);

  syncSourceBox.addItem("LTC", 1);
  syncSourceBox.addItem("MTC", 2);
  syncSourceBox.addItem("Interno", 3);
  syncSourceBox.setSelectedId(1, juce::dontSendNotification);
  // Cosmético neste marco: sem bus TC / hardware — não altera o motor.
  syncSourceBox.setEnabled(false);
  addAndMakeVisible(syncSourceBox);

  frameRateCaption.setText(cuedeck::u8s(u8"Taxa de frames"), juce::dontSendNotification);
  frameRateCaption.setFont(segoe(11.0f));
  frameRateCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(frameRateCaption);

  frameRateBox.addItem("24 fps", 24);
  frameRateBox.addItem("25 fps", 25);
  frameRateBox.addItem("29.97 fps", 2997);
  frameRateBox.addItem("30 fps", 30);
  frameRateBox.setSelectedId(25, juce::dontSendNotification);
  frameRateBox.setEnabled(false);
  addAndMakeVisible(frameRateBox);

  syncCosmeticNote.setText(cuedeck::u8s(u8"LTC / MTC desativados a pedido do operador."),
                           juce::dontSendNotification);
  syncCosmeticNote.setFont(segoe(11.0f));
  syncCosmeticNote.setColour(juce::Label::textColourId, warning);
  syncCosmeticNote.setMinimumHorizontalScale(0.65f);
  addAndMakeVisible(syncCosmeticNote);

  lockStatusLabel.setFont(segoe(12.0f, juce::Font::bold));
  lockStatusLabel.setJustificationType(juce::Justification::centred);
  addAndMakeVisible(lockStatusLabel);
  // Não inventar LOCK no arranque — alinhado ao TimecodeClock (Unlocked).
  setSyncLocked(false);

  clockLossCaption.setText(cuedeck::u8s(u8"Perda do relógio"), juce::dontSendNotification);
  clockLossCaption.setFont(segoe(11.0f));
  clockLossCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(clockLossCaption);

  clockLossPolicyBox.addItem(cuedeck::u8s(u8"Continuar interno"), 1);
  clockLossPolicyBox.addItem(cuedeck::u8s(u8"Parar tudo (StopAll)"), 2);
  clockLossPolicyBox.setSelectedId(1, juce::dontSendNotification);
  clockLossPolicyBox.onChange = [this]
  {
    if (onPrimaryClockLossPolicyChanged)
    {
      const auto id = clockLossPolicyBox.getSelectedId() == 2 ? "StopAll" : "ContinueInternal";
      onPrimaryClockLossPolicyChanged(id);
    }
  };
  addAndMakeVisible(clockLossPolicyBox);

  clockLossStatusLabel.setFont(segoe(11.0f));
  clockLossStatusLabel.setColour(juce::Label::textColourId, textSecondary);
  clockLossStatusLabel.setJustificationType(juce::Justification::centredLeft);
  clockLossStatusLabel.setMinimumHorizontalScale(0.6f);
  addAndMakeVisible(clockLossStatusLabel);

  cancelButton.setColour(juce::TextButton::buttonColourId, surface);
  cancelButton.setColour(juce::TextButton::textColourOffId, text);
  applyButton.setColour(juce::TextButton::buttonColourId, accent);
  applyButton.setColour(juce::TextButton::textColourOffId, background);
  cancelButton.setTooltip(cuedeck::u8s(u8"Descartar alterações de dispositivos desta vista"));
  applyButton.setTooltip(cuedeck::u8s(u8"Aplicar dispositivos/buffer (bloqueado em Espetáculo)"));
  addAndMakeVisible(cancelButton);
  addAndMakeVisible(applyButton);

  cancelButton.onClick = [this]
  {
    if (onCancel)
      onCancel();
  };

  applyButton.onClick = [this]
  {
    if (onApply)
      onApply(getDraftSampleRate(), getDraftBufferSize());
  };

  addAndMakeVisible(contentViewport);
  contentViewport.setViewedComponent(&formHost, false);
  contentViewport.setScrollBarsShown(true, false);
  contentViewport.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);

  // Chrome (título/nav/Aplicar) fica nesta vista; o formulário vai para o host com scroll.
  auto adopt = [this](juce::Component& c) { formHost.addAndMakeVisible(c); };
  adopt(sectionHintLabel);
  adopt(projectNameCaption);
  adopt(projectNameEditor);
  adopt(languageCaption);
  adopt(languageBox);
  adopt(recentCaption);
  adopt(recentBox);
  adopt(openRecentButton);
  adopt(clearRecentButton);
  adopt(resetDemoButton);
  adopt(resetBlankButton);
  adopt(exportDiagButton);
  adopt(exportCueSheetButton);
  adopt(exportMidiMapButton);
  adopt(copyProjectPathButton);
  adopt(restoreBackupButton);
  adopt(relinkMediaButton);
  adopt(captureSnapshotButton);
  adopt(removeLastSnapshotButton);
  adopt(pruneOrphansButton);
  adopt(snapshotCountLabel);
  adopt(sampleRateCaption);
  adopt(sampleRateBox);
  adopt(bufferCaption);
  adopt(bufferBox);
  adopt(stopFadeCaption);
  adopt(stopFadeBox);
  adopt(devicesCaption);
  for (auto& row : slotRows)
  {
    adopt(row.enable);
    adopt(row.device);
    adopt(row.master);
    adopt(row.status);
  }
  adopt(clockNote);
  adopt(secondaryStatusLabel);
  adopt(routingOutputsCaption);
  adopt(midiMapNote);
  adopt(oscStatusLabel);
  adopt(remoteCaption);
  adopt(failoverNoteLabel);
  adopt(failoverRoleBox);
  adopt(failoverHostEditor);
  adopt(failoverPortBox);
  adopt(failoverApplyButton);
  adopt(failoverTakeoverButton);
  adopt(failoverStatusLabel);
  adopt(remoteEnableToggle);
  adopt(remoteIpCaption);
  adopt(remoteIpBox);
  adopt(remoteUrlLabel);
  adopt(remoteStatusLabel);
  adopt(remoteClientsLabel);
  adopt(remoteClientsBox);
  adopt(remoteBlockButton);
  adopt(remoteUnblockButton);
  adopt(remoteRegenTokenButton);
  adopt(remoteSecurityNote);
  adopt(remoteQrImage);
  adopt(remoteQrHintLabel);
  adopt(midiInputCaption);
  adopt(midiInputBox);
  adopt(midiInputStatusLabel);
  adopt(midiOutputCaption);
  adopt(midiOutputBox);
  adopt(midiLearnCaption);
  adopt(midiLearnCommandBox);
  adopt(midiLearnStartButton);
  adopt(midiLearnCancelButton);
  adopt(midiLearnStatusLabel);
  adopt(midiClockStatusLabel);
  adopt(midiClockOutToggle);
  adopt(midiClockOutStartButton);
  adopt(midiClockOutContinueButton);
  adopt(midiClockOutStopButton);
  adopt(mtcStatusLabel);
  adopt(preflightToggle);
  adopt(jumpPreflightCueButton);
  adopt(preflightBody);
  adopt(masterRecordCaption);
  adopt(masterRecordStatusLabel);
  adopt(startMasterRecordButton);
  adopt(stopMasterRecordButton);
  adopt(cancelMasterRecordButton);
  adopt(testToneCaption);
  adopt(testToneStatusLabel);
  adopt(testToneKindBox);
  adopt(testToneGainBox);
  adopt(testToneChannelBox);
  adopt(testToneStartButton);
  adopt(testToneStopButton);
  adopt(syncCaption);
  adopt(syncSourceCaption);
  adopt(syncSourceBox);
  adopt(frameRateCaption);
  adopt(frameRateBox);
  adopt(syncCosmeticNote);
  adopt(lockStatusLabel);
  adopt(clockLossCaption);
  adopt(clockLossPolicyBox);
  adopt(clockLossStatusLabel);
  adopt(shortcutsPanel);

  wireDraftDirtyCallbacks();
  retranslate();
  // Arrancar em Geral: Áudio (routing + scan de dispositivos) só quando o utilizador abrir.
  selectSection(Section::Geral);
}

void SettingsView::setUiLanguage(const juce::String& languageCode)
{
  for (int i = 0; i < languageCodes.size(); ++i)
  {
    if (languageCodes[i] == languageCode)
    {
      languageBox.setSelectedId(i + 1, juce::dontSendNotification);
      return;
    }
  }
}

void SettingsView::retranslate()
{
  titleLabel.setText(cuedeck::tr("settings.title", u8"Configurações"), juce::dontSendNotification);
  geralButton.setButtonText(cuedeck::tr("settings.section.general", u8"Geral"));
  audioButton.setButtonText(cuedeck::tr("settings.section.audio", u8"Áudio"));
  midiButton.setButtonText(cuedeck::tr("settings.section.midi", u8"MIDI"));
  remoteNavButton.setButtonText(cuedeck::tr("settings.section.remote", u8"Remoto"));
  syncNavButton.setButtonText(cuedeck::tr("settings.section.sync", u8"Sync"));
  atalhosNavButton.setButtonText(cuedeck::tr("settings.section.shortcuts", u8"Atalhos"));
  projectNameCaption.setText(cuedeck::tr("settings.project_name", u8"Nome do projecto"),
                             juce::dontSendNotification);
  languageCaption.setText(cuedeck::tr("settings.language", u8"Idioma da interface"),
                          juce::dontSendNotification);
  languageBox.setTooltip(cuedeck::tr("settings.language.tip",
                                     u8"Aplica-se de imediato a esta máquina (não vai no .cuedeck)."));
  applyButton.setButtonText(cuedeck::tr("settings.apply", u8"Aplicar"));
  cancelButton.setButtonText(cuedeck::tr("settings.cancel", u8"Cancelar"));

  const auto previous = languageBox.getSelectedId() > 0
                          && languageBox.getSelectedId() <= languageCodes.size()
                        ? languageCodes[languageBox.getSelectedId() - 1]
                        : cuedeck::app::Localization::instance().getLanguage();
  languageCodes.clear();
  languageBox.clear(juce::dontSendNotification);
  int id = 1;
  for (const auto& lang : cuedeck::app::Localization::instance().availableLanguages())
  {
    languageCodes.add(lang.code);
    languageBox.addItem(lang.nativeName + " (" + lang.code + ")", id++);
  }
  setUiLanguage(previous);
  updateSectionHint();
  styleNavButton(geralButton, section == Section::Geral);
  styleNavButton(audioButton, section == Section::Audio);
  styleNavButton(midiButton, section == Section::Midi);
  styleNavButton(remoteNavButton, section == Section::Remoto);
  styleNavButton(syncNavButton, section == Section::Sync);
  styleNavButton(atalhosNavButton, section == Section::Atalhos);
  repaint();
}

void SettingsView::setKeyBindingStore(cuedeck::control::KeyBindingStore* store)
{
  shortcutsPanel.setStore(store);
}

SettingsView::~SettingsView()
{
  setRoutingPanel(nullptr);
}

void SettingsView::setBusyLoading(bool busy, const juce::String& message)
{
  loadingLabel.setVisible(busy);
  if (busy)
    loadingLabel.setText(message.isNotEmpty()
                           ? message
                           : cuedeck::u8s(u8"A carregar…"),
                         juce::dontSendNotification);
  resized();
}

void SettingsView::setRoutingPanel(juce::Component* panel)
{
  if (routingPanel != nullptr && routingPanelAttached)
  {
    formHost.removeChildComponent(routingPanel);
    routingPanelAttached = false;
  }
  routingPanel = panel;
  if (routingPanel != nullptr && section == Section::Audio)
  {
    formHost.addAndMakeVisible(*routingPanel);
    routingPanelAttached = true;
  }
  updateSectionVisibility();
  layoutFormHost();
}

void SettingsView::openAudioSection(bool scrollToRoutingOutputs)
{
  selectSection(Section::Audio);
  if (scrollToRoutingOutputs && routingPanel != nullptr)
  {
    layoutFormHost();
    const int targetY = juce::jmax(0, routingPanel->getY() - 8);
    contentViewport.setViewPosition(0, targetY);
  }
}

void SettingsView::markDraftDirty()
{
  draftDirty = true;
}

void SettingsView::wireDraftDirtyCallbacks()
{
  auto dirty = [this] { markDraftDirty(); };
  sampleRateBox.onChange = dirty;
  bufferBox.onChange = dirty;
  stopFadeBox.onChange = dirty;
  midiInputBox.onChange = dirty;
  midiOutputBox.onChange = dirty;
  midiClockOutToggle.onClick = [this]
  {
    markDraftDirty();
    if (onMidiClockOutToggle)
      onMidiClockOutToggle(midiClockOutToggle.getToggleState());
  };
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    auto& row = slotRows[(size_t) i];
    row.enable.onClick = [this] { markDraftDirty(); };
    row.device.onChange = [this] { markDraftDirty(); };
    row.master.onClick = [this, i]
    {
      markDraftDirty();
      if (slotRows[(size_t) i].master.getToggleState())
        syncMasterExclusive(i);
    };
  }
}

void SettingsView::paint(juce::Graphics& g)
{
  using namespace tokens;

  g.fillAll(background);
  g.setColour(panel);
  g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f);
  g.setColour(border);
  g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2.0f), 10.0f, 1.0f);

  if (! navBounds.isEmpty())
  {
    g.setColour(surface);
    g.fillRoundedRectangle(navBounds.toFloat(), 8.0f);
    g.setColour(border);
    g.drawRoundedRectangle(navBounds.toFloat(), 8.0f, 1.0f);
  }

  if (! contentBounds.isEmpty())
  {
    g.setColour(surface);
    g.fillRoundedRectangle(contentBounds.toFloat(), 8.0f);
    g.setColour(border);
    g.drawRoundedRectangle(contentBounds.toFloat(), 8.0f, 1.0f);
  }

  // Fundo opaco sob Aplicar/Cancelar para não “flutuar” sobre o Geral.
  auto footerBg = getLocalBounds().reduced(14).removeFromBottom(48);
  g.setColour(panel);
  g.fillRoundedRectangle(footerBg.toFloat(), 8.0f);
  g.setColour(border);
  g.drawRoundedRectangle(footerBg.toFloat(), 8.0f, 1.0f);
}

void SettingsView::resized()
{
  auto area = getLocalBounds().reduced(14);
  titleLabel.setBounds(area.removeFromTop(26));
  if (loadingLabel.isVisible())
  {
    area.removeFromTop(4);
    loadingLabel.setBounds(area.removeFromTop(18));
  }
  area.removeFromTop(8);

  // Faixa inferior fixa — evita Aplicar/Cancelar a sobrepor botões do Geral.
  auto footer = area.removeFromBottom(48);
  cancelButton.setBounds(footer.removeFromRight(110).reduced(0, 6));
  footer.removeFromRight(8);
  applyButton.setBounds(footer.removeFromRight(110).reduced(0, 6));
  cancelButton.toFront(false);
  applyButton.toFront(false);

  area.removeFromBottom(12);

  navBounds = area.removeFromLeft(160);
  area.removeFromLeft(12);
  contentBounds = area;
  contentViewport.setBounds(contentBounds);

  {
    auto nav = navBounds.reduced(10);
    for (auto* button : { &geralButton, &audioButton, &midiButton, &remoteNavButton, &syncNavButton,
                          &atalhosNavButton })
    {
      button->setBounds(nav.removeFromTop(30));
      nav.removeFromTop(6);
    }
  }

  layoutFormHost();
}

void SettingsView::layoutFormHost()
{
  const int viewW = juce::jmax(1, contentViewport.getWidth());
  const int scrollW = contentViewport.getVerticalScrollBar().isVisible()
                        ? contentViewport.getScrollBarThickness() : 0;
  const int width = juce::jmax(1, viewW - scrollW);
  auto content = juce::Rectangle<int>(0, 0, width, 4096).reduced(14);
  const int left = content.getX();
  const int usableW = content.getWidth();
  syncBounds = {};

  sectionHintLabel.setBounds(content.removeFromTop(44));
  content.removeFromTop(8);

  if (section == Section::Geral)
  {
    projectNameCaption.setBounds(content.removeFromTop(18));
    content.removeFromTop(4);
    projectNameEditor.setBounds(content.removeFromTop(28));
    content.removeFromTop(10);
    languageCaption.setBounds(content.removeFromTop(18));
    content.removeFromTop(4);
    languageBox.setBounds(content.removeFromTop(28).removeFromLeft(280));
    content.removeFromTop(10);
    recentCaption.setBounds(content.removeFromTop(22));
    content.removeFromTop(6);
    recentBox.setBounds(content.removeFromTop(28));
    content.removeFromTop(8);
    // Uma fila por par de botões — evita sobreposição em janelas estreitas.
    auto rowA = content.removeFromTop(28);
    openRecentButton.setBounds(rowA.removeFromLeft(140));
    rowA.removeFromLeft(8);
    clearRecentButton.setBounds(rowA.removeFromLeft(140));
    content.removeFromTop(8);
    auto rowB = content.removeFromTop(28);
    resetDemoButton.setBounds(rowB.removeFromLeft(140));
    rowB.removeFromLeft(8);
    resetBlankButton.setBounds(rowB.removeFromLeft(140));
    content.removeFromTop(8);
    exportDiagButton.setBounds(content.removeFromTop(28).removeFromLeft(220));
    content.removeFromTop(8);
    exportCueSheetButton.setBounds(content.removeFromTop(28).removeFromLeft(240));
    content.removeFromTop(8);
    exportMidiMapButton.setBounds(content.removeFromTop(28).removeFromLeft(220));
    content.removeFromTop(8);
    auto rowAuto = content.removeFromTop(28);
    autoSaveToggle.setBounds(rowAuto.removeFromLeft(120));
    rowAuto.removeFromLeft(10);
    autoSaveIntervalCaption.setBounds(rowAuto.removeFromLeft(110));
    rowAuto.removeFromLeft(6);
    autoSaveIntervalBox.setBounds(rowAuto.removeFromLeft(80));
    content.removeFromTop(8);
    auto rowIngest = content.removeFromTop(28);
    mediaIngestCaption.setBounds(rowIngest.removeFromLeft(130));
    rowIngest.removeFromLeft(6);
    mediaIngestBox.setBounds(rowIngest.removeFromLeft(260));
    content.removeFromTop(8);
    copyProjectPathButton.setBounds(content.removeFromTop(28).removeFromLeft(260));
    content.removeFromTop(8);
    restoreBackupButton.setBounds(content.removeFromTop(28).removeFromLeft(220));
    content.removeFromTop(8);
    relinkMediaButton.setBounds(content.removeFromTop(28).removeFromLeft(180));
    content.removeFromTop(8);
    captureSnapshotButton.setBounds(content.removeFromTop(28).removeFromLeft(240));
    content.removeFromTop(8);
    removeLastSnapshotButton.setBounds(content.removeFromTop(28).removeFromLeft(220));
    content.removeFromTop(8);
    auto row3 = content.removeFromTop(28);
    pruneOrphansButton.setBounds(row3.removeFromLeft(180));
    row3.removeFromLeft(8);
    snapshotCountLabel.setBounds(row3);
  }
  else if (section == Section::Audio)
  {
    sampleRateCaption.setBounds(content.removeFromTop(18));
    sampleRateBox.setBounds(content.removeFromTop(28).removeFromLeft(180));
    content.removeFromTop(10);
    bufferCaption.setBounds(content.removeFromTop(18));
    bufferBox.setBounds(content.removeFromTop(28).removeFromLeft(180));
    content.removeFromTop(8);
    stopFadeCaption.setBounds(content.removeFromTop(18));
    stopFadeBox.setBounds(content.removeFromTop(28).removeFromLeft(180));
    content.removeFromTop(14);
    devicesCaption.setBounds(content.removeFromTop(20));
    for (auto& row : slotRows)
    {
      auto line = content.removeFromTop(26);
      row.enable.setBounds(line.removeFromLeft(70));
      line.removeFromLeft(4);
      row.master.setBounds(line.removeFromLeft(110));
      line.removeFromLeft(4);
      row.device.setBounds(line.removeFromLeft(juce::jmin(220, line.getWidth() / 2)));
      line.removeFromLeft(6);
      row.status.setBounds(line);
      content.removeFromTop(4);
    }
    clockNote.setBounds(content.removeFromTop(28));
    content.removeFromTop(4);
    secondaryStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(12);
    routingOutputsCaption.setBounds(content.removeFromTop(20));
    content.removeFromTop(6);
    if (routingPanel != nullptr)
    {
      const int routingH = dynamic_cast<RoutingView*>(routingPanel) != nullptr
                             ? static_cast<RoutingView*>(routingPanel)->preferredContentHeight()
                             : 420;
      routingPanel->setBounds(content.removeFromTop(routingH).withWidth(usableW));
      routingPanel->setSize(routingPanel->getWidth(), routingH);
      routingPanel->resized();
      content.removeFromTop(12);
    }
    {
      auto pfRow = content.removeFromTop(24);
      preflightToggle.setBounds(pfRow.removeFromLeft(140));
      pfRow.removeFromLeft(8);
      jumpPreflightCueButton.setBounds(pfRow.removeFromLeft(110));
    }
    content.removeFromTop(4);
    if (preflightOpen)
    {
      const int bodyH = juce::jlimit(22, 72, juce::jmax(1, preflightLines.size()) * 18);
      preflightBody.setBounds(content.removeFromTop(bodyH));
      content.removeFromTop(6);
    }
    masterRecordCaption.setBounds(content.removeFromTop(20));
    masterRecordStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(4);
    auto recordRow = content.removeFromTop(28);
    startMasterRecordButton.setBounds(recordRow.removeFromLeft(130));
    recordRow.removeFromLeft(8);
    stopMasterRecordButton.setBounds(recordRow.removeFromLeft(80));
    recordRow.removeFromLeft(8);
    cancelMasterRecordButton.setBounds(recordRow.removeFromLeft(130));
    content.removeFromTop(14);
    testToneCaption.setBounds(content.removeFromTop(20));
    testToneStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(4);
    auto toneRow = content.removeFromTop(28);
    testToneKindBox.setBounds(toneRow.removeFromLeft(120));
    toneRow.removeFromLeft(6);
    testToneGainBox.setBounds(toneRow.removeFromLeft(80));
    toneRow.removeFromLeft(6);
    testToneChannelBox.setBounds(toneRow.removeFromLeft(110));
    toneRow.removeFromLeft(6);
    testToneStartButton.setBounds(toneRow.removeFromLeft(100));
    toneRow.removeFromLeft(6);
    testToneStopButton.setBounds(toneRow.removeFromLeft(90));
  }
  else if (section == Section::Midi)
  {
    midiMapNote.setBounds(content.removeFromTop(36));
    content.removeFromTop(4);
    oscStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(8);
    midiInputCaption.setBounds(content.removeFromTop(18));
    midiInputBox.setBounds(content.removeFromTop(28).removeFromLeft(juce::jmin(280, usableW)));
    content.removeFromTop(4);
    midiOutputCaption.setBounds(content.removeFromTop(18));
    midiOutputBox.setBounds(content.removeFromTop(28).removeFromLeft(juce::jmin(280, usableW)));
    content.removeFromTop(4);
    midiInputStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(4);
    midiLearnCaption.setBounds(content.removeFromTop(18));
    auto learnRow = content.removeFromTop(28);
    midiLearnCommandBox.setBounds(learnRow.removeFromLeft(110));
    learnRow.removeFromLeft(8);
    midiLearnStartButton.setBounds(learnRow.removeFromLeft(100));
    learnRow.removeFromLeft(8);
    midiLearnCancelButton.setBounds(learnRow.removeFromLeft(130));
    content.removeFromTop(4);
    midiLearnStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(2);
    midiClockStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(4);
    auto clockOutRow = content.removeFromTop(28);
    midiClockOutToggle.setBounds(clockOutRow.removeFromLeft(100));
    clockOutRow.removeFromLeft(6);
    midiClockOutStartButton.setBounds(clockOutRow.removeFromLeft(100));
    clockOutRow.removeFromLeft(6);
    midiClockOutContinueButton.setBounds(clockOutRow.removeFromLeft(90));
    clockOutRow.removeFromLeft(6);
    midiClockOutStopButton.setBounds(clockOutRow.removeFromLeft(100));
  }
  else if (section == Section::Remoto)
  {
    remoteCaption.setBounds(content.removeFromTop(20));
    content.removeFromTop(4);
    failoverNoteLabel.setBounds(content.removeFromTop(20));
    content.removeFromTop(4);
    auto foRow = content.removeFromTop(28);
    failoverRoleBox.setBounds(foRow.removeFromLeft(120));
    foRow.removeFromLeft(6);
    failoverHostEditor.setBounds(foRow.removeFromLeft(140));
    foRow.removeFromLeft(6);
    failoverPortBox.setBounds(foRow.removeFromLeft(90));
    foRow.removeFromLeft(6);
    failoverApplyButton.setBounds(foRow.removeFromLeft(130));
    foRow.removeFromLeft(6);
    failoverTakeoverButton.setBounds(foRow.removeFromLeft(100));
    content.removeFromTop(4);
    failoverStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(8);
    remoteEnableToggle.setBounds(content.removeFromTop(28).removeFromLeft(juce::jmin(220, usableW)));
    content.removeFromTop(6);
    remoteIpCaption.setBounds(content.removeFromTop(18));
    remoteIpBox.setBounds(content.removeFromTop(28).removeFromLeft(juce::jmin(280, usableW)));
    content.removeFromTop(4);
    remoteUrlLabel.setBounds(content.removeFromTop(36));
    content.removeFromTop(2);
    remoteStatusLabel.setBounds(content.removeFromTop(20));
    content.removeFromTop(4);
    remoteClientsLabel.setBounds(content.removeFromTop(20));
    content.removeFromTop(2);
    remoteClientsBox.setBounds(content.removeFromTop(28).removeFromLeft(juce::jmin(280, usableW)));
    content.removeFromTop(4);
    auto clientBtns = content.removeFromTop(28);
    remoteBlockButton.setBounds(clientBtns.removeFromLeft(120));
    clientBtns.removeFromLeft(8);
    remoteUnblockButton.setBounds(clientBtns.removeFromLeft(120));
    clientBtns.removeFromLeft(8);
    remoteRegenTokenButton.setBounds(clientBtns.removeFromLeft(150));
    content.removeFromTop(4);
    remoteSecurityNote.setBounds(content.removeFromTop(40));
    content.removeFromTop(4);
    auto qrRow = content.removeFromTop(148);
    remoteQrImage.setBounds(qrRow.removeFromLeft(148));
    qrRow.removeFromLeft(8);
    remoteQrHintLabel.setBounds(qrRow.removeFromTop(48));
  }
  else if (section == Section::Atalhos)
  {
    shortcutsPanel.setBounds(content.removeFromTop(juce::jmax(320, contentBounds.getHeight() - 80)));
  }
  else // Sync
  {
    syncBounds = juce::Rectangle<int>(left, content.getY(), usableW, 200);
    content.removeFromTop(200);
    auto sync = syncBounds.reduced(0, 0);
    syncCaption.setBounds(sync.removeFromTop(20));
    auto syncRow = sync.removeFromTop(28);
    syncSourceCaption.setBounds(syncRow.removeFromLeft(48));
    syncSourceBox.setBounds(syncRow.removeFromLeft(100));
    syncRow.removeFromLeft(16);
    frameRateCaption.setBounds(syncRow.removeFromLeft(100));
    frameRateBox.setBounds(syncRow.removeFromLeft(110));
    sync.removeFromTop(4);
    syncCosmeticNote.setBounds(sync.removeFromTop(18));
    sync.removeFromTop(6);
    lockStatusLabel.setBounds(sync.removeFromTop(28).removeFromLeft(220));
    sync.removeFromTop(6);
    auto lossRow = sync.removeFromTop(28);
    clockLossCaption.setBounds(lossRow.removeFromLeft(110));
    lossRow.removeFromLeft(8);
    clockLossPolicyBox.setBounds(lossRow.removeFromLeft(180));
    sync.removeFromTop(4);
    clockLossStatusLabel.setBounds(sync.removeFromTop(22));
    sync.removeFromTop(8);
    mtcStatusLabel.setBounds(sync.removeFromTop(22));
  }

  const int neededH = juce::jmax(contentBounds.getHeight(), content.getY() + 24);
  formHost.setSize(width, neededH);
}
void SettingsView::refresh(int sampleRate, int bufferSize, const juce::StringArray& deviceNames)
{
  // Actualizar lista de devices mesmo com rascunho sujo; não repor combos de taxa/buffer/slots.
  const auto previousDevices = devices;
  devices = deviceNames;
  if (devices.isEmpty())
    devices.add("(nenhum dispositivo detectado)");

  if (draftDirty)
  {
    if (devices != previousDevices)
      rebuildSlotDeviceMenus(); // preserva texto seleccionado
    repaint();
    return;
  }

  auto ensureItem = [](juce::ComboBox& box, int itemId, const juce::String& label)
  {
    bool found = false;
    for (int i = 0; i < box.getNumItems(); ++i)
    {
      if (box.getItemId(i) == itemId)
      {
        found = true;
        break;
      }
    }
    if (! found)
      box.addItem(label, itemId);
    box.setSelectedId(itemId, juce::dontSendNotification);
  };

  ensureItem(sampleRateBox, sampleRate,
             sampleRate >= 1000 ? juce::String(sampleRate / 1000.0, 1) + " kHz"
                                : juce::String(sampleRate) + " Hz");
  ensureItem(bufferBox, bufferSize, juce::String(bufferSize) + " samples");

  rebuildSlotDeviceMenus();
  repaint();
}

void SettingsView::setDeviceSlots(const std::vector<cuedeck::persistence::DeviceSlotDefinition>& slots,
                                  const juce::StringArray& slotStatuses)
{
  // Estados OK/erro actualizam sempre; toggles/combos só se o rascunho não estiver sujo.
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    auto& row = slotRows[(size_t) i];
    row.status.setText(juce::isPositiveAndBelow(i, slotStatuses.size())
                         ? slotStatuses[i]
                         : cuedeck::u8s(u8"fechado"),
                       juce::dontSendNotification);
  }

  if (draftDirty)
    return;

  rebuildSlotDeviceMenus();
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    auto& row = slotRows[(size_t) i];
    const bool has = juce::isPositiveAndBelow(i, (int) slots.size());
    cuedeck::ui::refresh::syncToggleFromModel(row.enable, has && slots[(size_t) i].enabled);
    cuedeck::ui::refresh::syncToggleFromModel(row.master, has && slots[(size_t) i].isMasterClock);
    if (cuedeck::ui::refresh::isInteracting(row.device))
      continue;
    const auto name = has ? slots[(size_t) i].deviceName : juce::String();
    if (name.isNotEmpty())
      row.device.setText(name, juce::dontSendNotification);
    else
      cuedeck::ui::refresh::syncComboSelectedId(row.device, 1);
  }
}

std::vector<cuedeck::persistence::DeviceSlotDefinition> SettingsView::getDraftDeviceSlots() const
{
  std::vector<cuedeck::persistence::DeviceSlotDefinition> out;
  int master = 0;
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    if (slotRows[(size_t) i].master.getToggleState())
      master = i;
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    cuedeck::persistence::DeviceSlotDefinition slot;
    slot.id = cuedeck::persistence::deviceSlotId(i);
    slot.enabled = slotRows[(size_t) i].enable.getToggleState() || i == master;
    slot.isMasterClock = (i == master);
    const auto text = slotRows[(size_t) i].device.getText();
    slot.deviceName = (text.startsWith("(") ? juce::String() : text);
    slot.openChannelCount = 0;
    out.push_back(std::move(slot));
  }
  return out;
}

void SettingsView::rebuildSlotDeviceMenus()
{
  for (auto& row : slotRows)
  {
    const auto selected = row.device.getText();
    row.device.clear(juce::dontSendNotification);
    row.device.addItem(cuedeck::u8s(u8"(nenhum)"), 1);
    int id = 2;
    for (const auto& name : devices)
    {
      if (name.startsWith("("))
        continue;
      row.device.addItem(name, id++);
    }
    if (selected.isNotEmpty() && ! selected.startsWith("("))
      row.device.setText(selected, juce::dontSendNotification);
    else
      row.device.setSelectedId(1, juce::dontSendNotification);
  }
}

void SettingsView::syncMasterExclusive(int masterIndex)
{
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
  {
    slotRows[(size_t) i].master.setToggleState(i == masterIndex, juce::dontSendNotification);
    if (i == masterIndex)
      slotRows[(size_t) i].enable.setToggleState(true, juce::dontSendNotification);
  }
}

void SettingsView::setPreflightLines(const juce::StringArray& lines,
                                     const juce::StringArray& cueIds)
{
  const bool same = preflightLines == lines && preflightCueIds == cueIds;
  preflightLines = lines;
  preflightCueIds = cueIds;
  if (preflightLines.isEmpty())
    preflightBody.setText(cuedeck::u8s(u8"Preflight check: sem avisos."), juce::dontSendNotification);
  else
    preflightBody.setText(preflightLines.joinIntoString("\n"), juce::dontSendNotification);
  jumpPreflightCueButton.setEnabled(firstPreflightCueId().isNotEmpty());
  if (! same && preflightOpen && section == Section::Audio)
    resized();
}

juce::String SettingsView::firstPreflightCueId() const
{
  for (const auto& id : preflightCueIds)
    if (id.isNotEmpty())
      return id;
  return {};
}

void SettingsView::openPreflightPanel()
{
  preflightOpen = true;
  preflightToggle.setToggleState(true, juce::dontSendNotification);
  selectSection(Section::Audio);
}

void SettingsView::setSecondaryDeviceStatus(const juce::String& status)
{
  const auto value = status.isNotEmpty() ? status : cuedeck::u8s(u8"sem estado.");
  secondaryStatusLabel.setText(cuedeck::u8s(u8"Satélites: ") + value,
                               juce::dontSendNotification);
}

void SettingsView::setMidiInputDevices(const juce::StringArray& names,
                                       const juce::StringArray& ids,
                                       const juce::String& selectedId)
{
  // Mesmo padrão que draftDirty: o timer não pode limpar o combo a meio da escolha.
  if (draftDirty || cuedeck::ui::refresh::isInteracting(midiInputBox))
    return;

  if (names == midiInputNames && ids == midiInputIds
      && midiInputBox.getNumItems() == names.size() + 1)
  {
    int selectedItemId = 1;
    const int count = juce::jmin(names.size(), ids.size());
    for (int i = 0; i < count; ++i)
      if (selectedId.isNotEmpty() && ids[i] == selectedId)
        selectedItemId = i + 2;
    cuedeck::ui::refresh::syncComboSelectedId(midiInputBox, selectedItemId);
    return;
  }

  midiInputNames = names;
  midiInputIds = ids;
  midiInputBox.clear(juce::dontSendNotification);
  midiInputBox.addItem(cuedeck::u8s(u8"(nenhuma entrada)"), 1);

  const int count = juce::jmin(names.size(), ids.size());
  int selectedItemId = 1;
  for (int i = 0; i < count; ++i)
  {
    const int itemId = i + 2;
    midiInputBox.addItem(names[i], itemId);
    if (selectedId.isNotEmpty() && ids[i] == selectedId)
      selectedItemId = itemId;
  }

  cuedeck::ui::refresh::syncComboSelectedId(midiInputBox, selectedItemId);
}

void SettingsView::setMidiOutputDevices(const juce::StringArray& names,
                                        const juce::StringArray& ids,
                                        const juce::String& selectedId)
{
  if (draftDirty || cuedeck::ui::refresh::isInteracting(midiOutputBox))
    return;

  if (names == midiOutputNames && ids == midiOutputIds
      && midiOutputBox.getNumItems() == names.size() + 1)
  {
    int selectedItemId = 1;
    const int count = juce::jmin(names.size(), ids.size());
    for (int i = 0; i < count; ++i)
      if (selectedId.isNotEmpty() && ids[i] == selectedId)
        selectedItemId = i + 2;
    cuedeck::ui::refresh::syncComboSelectedId(midiOutputBox, selectedItemId);
    return;
  }

  midiOutputNames = names;
  midiOutputIds = ids;
  midiOutputBox.clear(juce::dontSendNotification);
  midiOutputBox.addItem(cuedeck::u8s(u8"(nenhuma saída)"), 1);

  const int count = juce::jmin(names.size(), ids.size());
  int selectedItemId = 1;
  for (int i = 0; i < count; ++i)
  {
    const int itemId = i + 2;
    midiOutputBox.addItem(names[i], itemId);
    if (selectedId.isNotEmpty() && ids[i] == selectedId)
      selectedItemId = itemId;
  }

  cuedeck::ui::refresh::syncComboSelectedId(midiOutputBox, selectedItemId);
}

void SettingsView::setMidiInputStatus(const juce::String& status)
{
  midiInputStatusLabel.setText(status.isNotEmpty() ? status : cuedeck::u8s(u8"MIDI: sem estado."),
                               juce::dontSendNotification);
}

void SettingsView::setMidiLearnStatus(const juce::String& status, bool learning)
{
  midiLearnStatusLabel.setText(status.isNotEmpty() ? status : cuedeck::u8s(u8"MIDI Learn: inactivo."),
                               juce::dontSendNotification);
  // Em Espetáculo não se inicia Learn; Cancelar continua se já estava a aprender.
  midiLearnCommandBox.setEnabled(! structureLocked && ! learning);
  midiLearnStartButton.setEnabled(! structureLocked && ! learning);
  midiLearnCancelButton.setEnabled(learning);
}

int SettingsView::getMidiLearnCommandId() const
{
  return midiLearnCommandBox.getSelectedId();
}

void SettingsView::setMidiClockStatus(const juce::String& status)
{
  midiClockStatusLabel.setText(status.isNotEmpty()
                                 ? status
                                 : cuedeck::u8s(u8"MIDI Clock: parado (não comanda o áudio)"),
                               juce::dontSendNotification);
}

void SettingsView::setMidiClockOutEnabled(bool enabled, bool running)
{
  cuedeck::ui::refresh::syncToggleFromModel(midiClockOutToggle, enabled);
  midiClockOutStartButton.setEnabled(enabled && ! running);
  midiClockOutContinueButton.setEnabled(enabled && ! running);
  midiClockOutStopButton.setEnabled(enabled && running);
}

void SettingsView::setMtcStatus(const juce::String& status)
{
  mtcStatusLabel.setText(status.isNotEmpty()
                           ? status
                           : cuedeck::u8s(u8"MTC: à espera de quarter-frames (sintético; não é hardware)."),
                         juce::dontSendNotification);
}

void SettingsView::setRemoteControlStatus(bool running,
                                          const juce::StringArray& networkAddresses,
                                          const juce::String& bindAddress,
                                          const juce::String& url,
                                          const juce::String& status,
                                          int activeClients,
                                          const juce::StringArray& clientRows,
                                          const juce::Image& qr)
{
  // Não repor o toggle a meio do clique (refreshAll a ~15 Hz).
  cuedeck::ui::refresh::syncToggleFromModel(remoteEnableToggle, running);

  if (networkAddresses != remoteIpAddresses
      && ! cuedeck::ui::refresh::isInteracting(remoteIpBox))
  {
    remoteIpAddresses = networkAddresses;
    remoteIpBox.clear(juce::dontSendNotification);
    for (int i = 0; i < remoteIpAddresses.size(); ++i)
    {
      const auto ip = remoteIpAddresses[i];
      const auto label = (ip == "127.0.0.1")
                           ? (ip + cuedeck::u8s(u8" (só este PC)"))
                           : ip;
      remoteIpBox.addItem(label, i + 1);
    }
  }

  int selectedId = 0;
  for (int i = 0; i < remoteIpAddresses.size(); ++i)
    if (remoteIpAddresses[i] == bindAddress)
      selectedId = i + 1;
  if (selectedId == 0 && remoteIpBox.getNumItems() > 0)
    selectedId = 1;
  if (selectedId > 0)
    cuedeck::ui::refresh::syncComboSelectedId(remoteIpBox, selectedId);

  const auto urlText = url.isNotEmpty()
                         ? (juce::String("URL: ") + url)
                         : cuedeck::u8s(u8"URL: — (arrancar o servidor)");
  if (remoteUrlLabel.getText() != urlText)
    remoteUrlLabel.setText(urlText, juce::dontSendNotification);
  if (remoteStatusLabel.getText() != status)
    remoteStatusLabel.setText(status, juce::dontSendNotification);

  const auto clientsText = cuedeck::u8s(u8"Clientes ligados: ") + juce::String(activeClients);
  if (remoteClientsLabel.getText() != clientsText)
    remoteClientsLabel.setText(clientsText, juce::dontSendNotification);

  if (! cuedeck::ui::refresh::isInteracting(remoteClientsBox))
  {
    juce::StringArray nextIps;
    for (const auto& row : clientRows)
      nextIps.add(row.upToFirstOccurrenceOf(" ", false, false));

    if (nextIps != remoteClientIps || remoteClientsBox.getNumItems() != clientRows.size())
    {
      const auto previousText = remoteClientsBox.getText();
      remoteClientsBox.clear(juce::dontSendNotification);
      remoteClientIps = nextIps;
      int clientSelected = 0;
      for (int i = 0; i < clientRows.size(); ++i)
      {
        remoteClientsBox.addItem(clientRows[i], i + 1);
        if (previousText.isNotEmpty() && clientRows[i] == previousText)
          clientSelected = i + 1;
      }
      if (clientSelected > 0)
        cuedeck::ui::refresh::syncComboSelectedId(remoteClientsBox, clientSelected);
      else if (remoteClientsBox.getNumItems() > 0)
        cuedeck::ui::refresh::syncComboSelectedId(remoteClientsBox, 1);
    }
  }

  const bool onRemoto = section == Section::Remoto;
  if (qr.isValid())
  {
    remoteQrImage.setImage(qr);
    remoteQrHintLabel.setText(cuedeck::u8s(u8"Leia o QR no telemóvel/tablet (mesma rede Wi‑Fi)."),
                              juce::dontSendNotification);
  }
  else
  {
    remoteQrImage.setImage({});
    if (! running)
      remoteQrHintLabel.setText(cuedeck::u8s(u8"Active o servidor para gerar o QR e o URL."),
                                juce::dontSendNotification);
    else if (url.isEmpty())
      remoteQrHintLabel.setText(cuedeck::u8s(u8"Servidor activo, mas sem URL pública. Verifique o IP e a porta."),
                                juce::dontSendNotification);
    else
      remoteQrHintLabel.setText(cuedeck::u8s(u8"Não foi possível gerar o QR. Use o URL acima."),
                                juce::dontSendNotification);
  }
  // QR só no separador Remoto e só com imagem válida.
  remoteQrImage.setVisible(onRemoto && qr.isValid());
  remoteQrHintLabel.setVisible(onRemoto);
}

void SettingsView::setFailoverStatus(const juce::String& status)
{
  failoverStatusLabel.setText(status, juce::dontSendNotification);
}

void SettingsView::setTestToneStatus(bool running, bool allowed)
{
  testToneStartButton.setEnabled(allowed && ! running);
  testToneStopButton.setEnabled(allowed && running);
  testToneKindBox.setEnabled(allowed && ! running);
  testToneGainBox.setEnabled(allowed && ! running);
  testToneChannelBox.setEnabled(allowed && ! running);
  if (! allowed)
    testToneStatusLabel.setText(cuedeck::u8s(u8"Indisponível em Espetáculo."), juce::dontSendNotification);
  else if (running)
    testToneStatusLabel.setText(cuedeck::u8s(u8"A tocar no dispositivo master (com rampa)…"), juce::dontSendNotification);
  else
    testToneStatusLabel.setText(cuedeck::u8s(u8"Parado."), juce::dontSendNotification);
}

void SettingsView::setMasterRecordingStatus(const juce::String& status, bool recording)
{
  masterRecordStatusLabel.setText(status.isNotEmpty() ? status : cuedeck::u8s(u8"Sem gravação."),
                                  juce::dontSendNotification);
  startMasterRecordButton.setEnabled(! recording);
  stopMasterRecordButton.setEnabled(recording);
  cancelMasterRecordButton.setEnabled(recording);
}

void SettingsView::setSyncLocked(bool locked)
{
  juce::ignoreUnused(locked);
  syncLocked = false;
  lockStatusLabel.setText("LTC / MTC desativados", juce::dontSendNotification);
  lockStatusLabel.setColour(juce::Label::textColourId, tokens::textSecondary);
  clockLossPolicyBox.setEnabled(false);
}

void SettingsView::setPrimaryClockLossPolicy(const juce::String& policyId)
{
  const int id = policyId.equalsIgnoreCase("StopAll") ? 2 : 1;
  clockLossPolicyBox.setSelectedId(id, juce::dontSendNotification);
}

void SettingsView::setPrimaryClockLossStatus(const juce::String& status)
{
  clockLossStatusLabel.setText(status.isNotEmpty()
                                 ? status
                                 : cuedeck::u8s(u8"Sem perda de lock recente."),
                               juce::dontSendNotification);
}

int SettingsView::getDraftSampleRate() const
{
  return sampleRateBox.getSelectedId();
}

int SettingsView::getDraftBufferSize() const
{
  return bufferBox.getSelectedId();
}

double SettingsView::getDraftStopAllFadeSec() const
{
  return (double) stopFadeBox.getSelectedId() / 1000.0;
}

void SettingsView::setStopAllFadeSec(double sec)
{
  const int ms = juce::jmax(1, juce::roundToInt(sec * 1000.0));
  int bestId = 100;
  int bestDiff = 100000;
  for (int i = 0; i < stopFadeBox.getNumItems(); ++i)
  {
    const int id = stopFadeBox.getItemId(i);
    const int d = std::abs(id - ms);
    if (d < bestDiff)
    {
      bestDiff = d;
      bestId = id;
    }
  }
  stopFadeBox.setSelectedId(bestId, juce::dontSendNotification);
}

juce::String SettingsView::getSelectedDeviceName() const
{
  for (const auto& row : slotRows)
    if (row.master.getToggleState())
    {
      const auto text = row.device.getText();
      return text.startsWith("(") ? juce::String() : text;
    }
  return {};
}

juce::String SettingsView::getSelectedMidiInputId() const
{
  const int itemId = midiInputBox.getSelectedId();
  if (itemId <= 1)
    return {};
  const int index = itemId - 2;
  if (juce::isPositiveAndBelow(index, midiInputIds.size()))
    return midiInputIds[index];
  return {};
}

juce::String SettingsView::getSelectedMidiInputName() const
{
  const int itemId = midiInputBox.getSelectedId();
  if (itemId <= 1)
    return {};
  const int index = itemId - 2;
  if (juce::isPositiveAndBelow(index, midiInputNames.size()))
    return midiInputNames[index];
  return {};
}

juce::String SettingsView::getSelectedMidiOutputId() const
{
  const int itemId = midiOutputBox.getSelectedId();
  if (itemId <= 1)
    return {};
  const int index = itemId - 2;
  if (juce::isPositiveAndBelow(index, midiOutputIds.size()))
    return midiOutputIds[index];
  return {};
}

juce::String SettingsView::getSelectedMidiOutputName() const
{
  const int itemId = midiOutputBox.getSelectedId();
  if (itemId <= 1)
    return {};
  const int index = itemId - 2;
  if (juce::isPositiveAndBelow(index, midiOutputNames.size()))
    return midiOutputNames[index];
  return {};
}

void SettingsView::setAutoSaveState(bool enabled, int intervalMinutes)
{
  autoSaveToggle.setToggleState(enabled, juce::dontSendNotification);
  const int id = autoSaveIntervalBox.getNumItems() > 0
                   ? juce::jlimit(1, 30, intervalMinutes)
                   : 5;
  if (autoSaveIntervalBox.indexOfItemId(id) >= 0)
    autoSaveIntervalBox.setSelectedId(id, juce::dontSendNotification);
  else
    autoSaveIntervalBox.setSelectedId(5, juce::dontSendNotification);
  autoSaveIntervalBox.setEnabled(enabled);
}

void SettingsView::setMediaIngestMode(const juce::String& mode)
{
  const auto m = mode.trim().toLowerCase();
  const int id = m == "copy" ? 2 : (m == "move" ? 3 : 1);
  mediaIngestBox.setSelectedId(id, juce::dontSendNotification);
}

juce::String SettingsView::sectionHintText(Section section)
{
  switch (section)
  {
    case Section::Geral:
      return cuedeck::u8s(u8"Projecto, recentes, auto-save, exportações, backup e snapshots.");
    case Section::Audio:
      return cuedeck::u8s(u8"Dispositivos, sample rate, buffer, patch de saídas, preflight e gravação. ")
             + cuedeck::u8s(u8"Inserts VST3: vista Mixer.");
    case Section::Midi:
      return cuedeck::u8s(u8"Portas MIDI, Learn e Clock. Sem fallback silencioso de dispositivo.");
    case Section::Remoto:
      return cuedeck::u8s(u8"Servidor HTTP local e QR para controlo na rede (telemóvel/tablet).");
    case Section::Sync:
      return cuedeck::u8s(u8"Timecode e política de perda do relógio (LTC/MTC suspensos neste marco).");
    case Section::Atalhos:
      return cuedeck::u8s(u8"Atalhos de teclado desta máquina. Abrir outro espectáculo não os altera.");
  }
  return {};
}

void SettingsView::updateSectionHint()
{
  sectionHintLabel.setText(sectionHintText(section), juce::dontSendNotification);
}

void SettingsView::selectSection(Section next)
{
  section = next;
  contentViewport.setViewPosition(0, 0);
  styleNavButton(geralButton, section == Section::Geral);
  styleNavButton(audioButton, section == Section::Audio);
  styleNavButton(midiButton, section == Section::Midi);
  styleNavButton(remoteNavButton, section == Section::Remoto);
  styleNavButton(syncNavButton, section == Section::Sync);
  styleNavButton(atalhosNavButton, section == Section::Atalhos);

  // RoutingView só entra no formulário no separador Áudio (evita layout pesado noutros tabs).
  if (section == Section::Audio && routingPanel != nullptr && ! routingPanelAttached)
  {
    formHost.addAndMakeVisible(*routingPanel);
    routingPanelAttached = true;
  }
  else if (section != Section::Audio && routingPanel != nullptr && routingPanelAttached)
  {
    formHost.removeChildComponent(routingPanel);
    routingPanelAttached = false;
  }

  if (section == Section::Atalhos)
  {
    if (shortcutsPanel.getParentComponent() != &formHost)
      formHost.addAndMakeVisible(shortcutsPanel);
    shortcutsPanel.reload();
  }

  updateSectionHint();
  updateSectionVisibility();
  contentViewport.setViewPosition(0, 0);
  resized();
  repaint();

  juce::String sectionId;
  switch (section)
  {
    case Section::Geral: sectionId = "geral"; break;
    case Section::Audio: sectionId = "audio"; break;
    case Section::Midi: sectionId = "midi"; break;
    case Section::Remoto: sectionId = "remoto"; break;
    case Section::Sync: sectionId = "sync"; break;
    case Section::Atalhos: sectionId = "atalhos"; break;
  }
  if (onRequestHeavyRefresh && sectionId.isNotEmpty())
    onRequestHeavyRefresh(sectionId);
}

void SettingsView::setRecentProjects(const juce::StringArray& paths)
{
  recentPaths = paths;
  recentBox.clear(juce::dontSendNotification);
  int id = 1;
  for (const auto& p : recentPaths)
  {
    recentBox.addItem(juce::File(p).getFileName() + cuedeck::u8s(u8" — ") + p, id++);
  }
  if (recentPaths.isEmpty())
    recentBox.addItem(cuedeck::u8s(u8"(nenhum recente)"), 1);
  recentBox.setSelectedId(1, juce::dontSendNotification);
}

void SettingsView::setSnapshotCount(int count)
{
  snapshotCountLabel.setText(cuedeck::u8s(u8"Snapshots: ") + juce::String(juce::jmax(0, count)),
                             juce::dontSendNotification);
}

void SettingsView::setProjectName(const juce::String& name)
{
  if (projectNameEditor.hasKeyboardFocus(true))
    return;
  projectNameEditor.setText(name, juce::dontSendNotification);
}

juce::String SettingsView::getDraftProjectName() const
{
  return projectNameEditor.getText().trim();
}

void SettingsView::updateSectionVisibility()
{
  const bool geral = section == Section::Geral;
  const bool audio = section == Section::Audio;
  const bool midi = section == Section::Midi;
  const bool remoto = section == Section::Remoto;
  const bool sync = section == Section::Sync;
  const bool atalhos = section == Section::Atalhos;

  sectionHintLabel.setVisible(true);
  shortcutsPanel.setVisible(atalhos);

  projectNameCaption.setVisible(geral);
  projectNameEditor.setVisible(geral);
  languageCaption.setVisible(geral);
  languageBox.setVisible(geral);
  recentCaption.setVisible(geral);
  recentBox.setVisible(geral);
  openRecentButton.setVisible(geral);
  clearRecentButton.setVisible(geral);
  resetDemoButton.setVisible(geral);
  resetBlankButton.setVisible(geral);
  exportDiagButton.setVisible(geral);
  exportCueSheetButton.setVisible(geral);
  exportMidiMapButton.setVisible(geral);
  autoSaveToggle.setVisible(geral);
  autoSaveIntervalCaption.setVisible(geral);
  autoSaveIntervalBox.setVisible(geral);
  autoSaveIntervalBox.setEnabled(autoSaveToggle.getToggleState());
  mediaIngestCaption.setVisible(geral);
  mediaIngestBox.setVisible(geral);
  copyProjectPathButton.setVisible(geral);
  restoreBackupButton.setVisible(geral);
  relinkMediaButton.setVisible(geral);
  captureSnapshotButton.setVisible(geral);
  removeLastSnapshotButton.setVisible(geral);
  pruneOrphansButton.setVisible(geral);
  snapshotCountLabel.setVisible(geral);

  sampleRateCaption.setVisible(audio);
  sampleRateBox.setVisible(audio);
  bufferCaption.setVisible(audio);
  bufferBox.setVisible(audio);
  stopFadeCaption.setVisible(audio);
  stopFadeBox.setVisible(audio);
  devicesCaption.setVisible(audio);
  for (auto& row : slotRows)
  {
    row.enable.setVisible(audio);
    row.device.setVisible(audio);
    row.master.setVisible(audio);
    row.status.setVisible(audio);
  }
  clockNote.setVisible(audio);
  secondaryStatusLabel.setVisible(audio);
  routingOutputsCaption.setVisible(audio);
  if (routingPanel != nullptr)
    routingPanel->setVisible(audio);
  preflightToggle.setVisible(audio);
  jumpPreflightCueButton.setVisible(audio);
  preflightBody.setVisible(audio && preflightOpen);
  masterRecordCaption.setVisible(audio);
  masterRecordStatusLabel.setVisible(audio);
  startMasterRecordButton.setVisible(audio);
  stopMasterRecordButton.setVisible(audio);
  cancelMasterRecordButton.setVisible(audio);
  testToneCaption.setVisible(audio);
  testToneStatusLabel.setVisible(audio);
  testToneKindBox.setVisible(audio);
  testToneGainBox.setVisible(audio);
  testToneChannelBox.setVisible(audio);
  testToneStartButton.setVisible(audio);
  testToneStopButton.setVisible(audio);

  midiMapNote.setVisible(midi);
  oscStatusLabel.setVisible(midi);
  midiInputCaption.setVisible(midi);
  midiInputBox.setVisible(midi);
  midiOutputCaption.setVisible(midi);
  midiOutputBox.setVisible(midi);
  midiInputStatusLabel.setVisible(midi);
  midiLearnCaption.setVisible(midi);
  midiLearnCommandBox.setVisible(midi);
  midiLearnStartButton.setVisible(midi);
  midiLearnCancelButton.setVisible(midi);
  midiLearnStatusLabel.setVisible(midi);
  midiClockStatusLabel.setVisible(midi);
  midiClockOutToggle.setVisible(midi);
  midiClockOutStartButton.setVisible(midi);
  midiClockOutContinueButton.setVisible(midi);
  midiClockOutStopButton.setVisible(midi);

  remoteCaption.setVisible(remoto);
  failoverNoteLabel.setVisible(remoto);
  failoverRoleBox.setVisible(remoto);
  failoverHostEditor.setVisible(remoto);
  failoverPortBox.setVisible(remoto);
  failoverApplyButton.setVisible(remoto);
  failoverTakeoverButton.setVisible(remoto);
  failoverStatusLabel.setVisible(remoto);
  remoteEnableToggle.setVisible(remoto);
  remoteIpCaption.setVisible(remoto);
  remoteIpBox.setVisible(remoto);
  remoteUrlLabel.setVisible(remoto);
  remoteStatusLabel.setVisible(remoto);
  remoteClientsLabel.setVisible(remoto);
  remoteClientsBox.setVisible(remoto);
  remoteBlockButton.setVisible(remoto);
  remoteUnblockButton.setVisible(remoto);
  remoteRegenTokenButton.setVisible(remoto);
  remoteSecurityNote.setVisible(remoto);
  // Visibilidade fina do QR fica em setRemoteControlStatus (só com imagem válida).
  if (! remoto)
  {
    remoteQrImage.setVisible(false);
    remoteQrHintLabel.setVisible(false);
  }
  else
  {
    remoteQrHintLabel.setVisible(true);
  }

  syncCaption.setVisible(sync);
  syncSourceCaption.setVisible(sync);
  syncSourceBox.setVisible(sync);
  frameRateCaption.setVisible(sync);
  frameRateBox.setVisible(sync);
  syncCosmeticNote.setVisible(sync);
  lockStatusLabel.setVisible(sync);
  clockLossCaption.setVisible(sync);
  clockLossPolicyBox.setVisible(sync);
  clockLossStatusLabel.setVisible(sync);
  mtcStatusLabel.setVisible(sync);
}

void SettingsView::styleNavButton(juce::TextButton& button, bool active)
{
  using namespace tokens;
  button.setColour(juce::TextButton::buttonColourId, active ? accent : surface);
  button.setColour(juce::TextButton::textColourOffId, active ? background : text);
}

}

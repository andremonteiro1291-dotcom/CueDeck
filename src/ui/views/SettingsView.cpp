#include "ui/views/SettingsView.h"
#include "app/Utf8.h"

#include "ui/LookAndFeelTokens.h"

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
                       ? cuedeck::u8s(u8"Configurações (Espetáculo — edição estrutural bloqueada)")
                       : cuedeck::u8s(u8"Configurações"),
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

  // Edição de projecto / dispositivos — bloqueada. Export / preflight / gravação ficam.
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
  lockCtrl(deviceList);
  lockCtrl(midiInputBox);
  lockCtrl(midiOutputBox);
  lockCtrl(midiLearnCommandBox);
  lockCtrl(midiLearnStartButton);
  lockCtrl(midiClockOutToggle);
  lockCtrl(clockLossPolicyBox);
  lockCtrl(applyButton);
}

SettingsView::SettingsView()
{
  using namespace tokens;

  titleLabel.setText(cuedeck::u8s(u8"Configurações"), juce::dontSendNotification);
  titleLabel.setFont(segoe(14.0f, juce::Font::bold));
  titleLabel.setColour(juce::Label::textColourId, accent);
  addAndMakeVisible(titleLabel);

  addAndMakeVisible(geralButton);
  addAndMakeVisible(audioButton);

  projectNameCaption.setText(cuedeck::u8s(u8"Nome do projecto"), juce::dontSendNotification);
  projectNameCaption.setFont(segoe(12.0f, juce::Font::bold));
  projectNameCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(projectNameCaption);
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
  clearRecentButton.setTooltip(cuedeck::u8s(u8"Limpa a lista de recentes nesta máquina — não apaga ficheiros .json"));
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
  exportDiagButton.setTooltip(cuedeck::u8s(u8"Markdown em Documentos/CueDeck — só local, sem telemetria; não substitui Guardar o .json"));
  exportDiagButton.onClick = [this]
  {
    if (onExportDiagnostic)
      onExportDiagnostic();
  };
  addAndMakeVisible(exportDiagButton);
  exportCueSheetButton.setColour(juce::TextButton::buttonColourId, surface);
  exportCueSheetButton.setColour(juce::TextButton::textColourOffId, text);
  exportCueSheetButton.setTooltip(
      cuedeck::u8s(u8"TSV da lista de cues (+ clipboard) — não substitui Guardar o projecto .json"));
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
  copyProjectPathButton.setColour(juce::TextButton::buttonColourId, surface);
  copyProjectPathButton.setColour(juce::TextButton::textColourOffId, text);
  copyProjectPathButton.setTooltip(cuedeck::u8s(
      u8"Copia o caminho absoluto do .json para a área de transferência — não guarda o projecto"));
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
  captureSnapshotButton.setTooltip(cuedeck::u8s(u8"Captura só gains de bus — sem plugins/EQ/UI (bloqueado em Espetáculo)"));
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

  sampleRateCaption.setText("Taxa de amostragem", juce::dontSendNotification);
  sampleRateCaption.setFont(segoe(12.0f));
  sampleRateCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(sampleRateCaption);

  sampleRateBox.addItem("44.1 kHz", 44100);
  sampleRateBox.addItem("48 kHz", 48000);
  sampleRateBox.addItem("96 kHz", 96000);
  sampleRateBox.setSelectedId(48000, juce::dontSendNotification);
  addAndMakeVisible(sampleRateBox);

  bufferCaption.setText(cuedeck::u8s(u8"Buffer (latência)"), juce::dontSendNotification);
  bufferCaption.setFont(segoe(12.0f));
  bufferCaption.setColour(juce::Label::textColourId, textSecondary);
  addAndMakeVisible(bufferCaption);

  bufferBox.addItem("64 samples", 64);
  bufferBox.addItem("128 samples", 128);
  bufferBox.addItem("256 samples", 256);
  bufferBox.addItem("512 samples", 512);
  bufferBox.addItem("1024 samples", 1024);
  bufferBox.setSelectedId(256, juce::dontSendNotification);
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
  secondaryStatusLabel.setText(cuedeck::u8s(u8"Saída secundária: sem estado."), juce::dontSendNotification);
  addAndMakeVisible(secondaryStatusLabel);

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
  midiClockOutToggle.onClick = [this]
  {
    if (onMidiClockOutToggle)
      onMidiClockOutToggle(midiClockOutToggle.getToggleState());
  };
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

  preflightToggle.setButtonText(cuedeck::u8s(u8"Preflight"));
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
      cuedeck::u8s(u8"Salta para a primeira cue referida num aviso Preflight (inactivo sem cueId)"));
  jumpPreflightCueButton.onClick = [this]
  {
    if (onJumpFirstPreflightCue)
      onJumpFirstPreflightCue();
  };
  addAndMakeVisible(jumpPreflightCueButton);

  preflightBody.setText(cuedeck::u8s(u8"Preflight: sem avisos."), juce::dontSendNotification);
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

  devicesCaption.setText(cuedeck::u8s(u8"Dispositivos de áudio disponíveis"), juce::dontSendNotification);
  devicesCaption.setFont(segoe(12.0f, juce::Font::bold));
  devicesCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(devicesCaption);

  deviceList.setModel(&deviceModel);
  deviceList.setColour(juce::ListBox::backgroundColourId, surface);
  deviceList.setColour(juce::ListBox::outlineColourId, border);
  deviceList.setRowHeight(28);
  addAndMakeVisible(deviceList);

  syncCaption.setText(cuedeck::u8s(u8"Sincronização"), juce::dontSendNotification);
  syncCaption.setFont(segoe(12.0f, juce::Font::bold));
  syncCaption.setColour(juce::Label::textColourId, text);
  addAndMakeVisible(syncCaption);

  syncSourceCaption.setText("Fonte", juce::dontSendNotification);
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

  frameRateCaption.setText("Taxa de frames", juce::dontSendNotification);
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

  syncCosmeticNote.setText(cuedeck::u8s(u8"Fonte/fps: só leitura neste marco (sem LTC/MTC físico nem bus TC)."),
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

  selectSection(Section::Audio);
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

  if (section == Section::Audio && ! syncBounds.isEmpty())
  {
    g.setColour(panel);
    g.fillRoundedRectangle(syncBounds.toFloat(), 8.0f);
    g.setColour(border);
    g.drawRoundedRectangle(syncBounds.toFloat(), 8.0f, 1.0f);
  }

}

void SettingsView::resized()
{
  auto area = getLocalBounds().reduced(14);
  titleLabel.setBounds(area.removeFromTop(26));
  area.removeFromTop(8);

  auto footer = area.removeFromBottom(40);
  applyButton.setBounds(footer.removeFromRight(110));
  footer.removeFromRight(8);
  cancelButton.setBounds(footer.removeFromRight(110));

  area.removeFromBottom(10);

  navBounds = area.removeFromLeft(160);
  area.removeFromLeft(12);
  contentBounds = area;

  {
    auto nav = navBounds.reduced(10);
    geralButton.setBounds(nav.removeFromTop(34));
    nav.removeFromTop(8);
    audioButton.setBounds(nav.removeFromTop(34));
  }

  if (section == Section::Geral)
  {
    auto content = contentBounds;
    projectNameCaption.setBounds(content.removeFromTop(18));
    content.removeFromTop(4);
    projectNameEditor.setBounds(content.removeFromTop(28));
    content.removeFromTop(10);
    recentCaption.setBounds(content.removeFromTop(22));
    content.removeFromTop(6);
    recentBox.setBounds(content.removeFromTop(28));
    content.removeFromTop(8);
    auto row = content.removeFromTop(28);
    openRecentButton.setBounds(row.removeFromLeft(100));
    row.removeFromLeft(6);
    clearRecentButton.setBounds(row.removeFromLeft(110));
    row.removeFromLeft(6);
    resetDemoButton.setBounds(row.removeFromLeft(100));
    row.removeFromLeft(6);
    resetBlankButton.setBounds(row.removeFromLeft(110));
    content.removeFromTop(8);
    auto rowDiag = content.removeFromTop(28);
    exportDiagButton.setBounds(rowDiag.removeFromLeft(160));
    rowDiag.removeFromLeft(8);
    exportCueSheetButton.setBounds(rowDiag.removeFromLeft(180));
    rowDiag.removeFromLeft(8);
    exportMidiMapButton.setBounds(rowDiag.removeFromLeft(160));
    content.removeFromTop(8);
    auto rowPath = content.removeFromTop(28);
    copyProjectPathButton.setBounds(rowPath.removeFromLeft(220));
    rowPath.removeFromLeft(8);
    restoreBackupButton.setBounds(rowPath.removeFromLeft(180));
    content.removeFromTop(8);
    auto row2 = content.removeFromTop(28);
    relinkMediaButton.setBounds(row2.removeFromLeft(140));
    row2.removeFromLeft(8);
    captureSnapshotButton.setBounds(row2.removeFromLeft(200));
    content.removeFromTop(8);
    auto row3 = content.removeFromTop(28);
    removeLastSnapshotButton.setBounds(row3.removeFromLeft(180));
    row3.removeFromLeft(8);
    pruneOrphansButton.setBounds(row3.removeFromLeft(160));
    row3.removeFromLeft(8);
    snapshotCountLabel.setBounds(row3);
  }

  auto content = contentBounds.reduced(14);
  if (section == Section::Audio)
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
    deviceList.setBounds(content.removeFromTop(juce::jmin(100, content.getHeight() / 3)));
    content.removeFromTop(6);
    clockNote.setBounds(content.removeFromTop(28));
    content.removeFromTop(4);
    secondaryStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(4);
    midiMapNote.setBounds(content.removeFromTop(36));
    content.removeFromTop(2);
    oscStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(4);
    midiInputCaption.setBounds(content.removeFromTop(18));
    midiInputBox.setBounds(content.removeFromTop(28).removeFromLeft(280));
    content.removeFromTop(4);
    midiOutputCaption.setBounds(content.removeFromTop(18));
    midiOutputBox.setBounds(content.removeFromTop(28).removeFromLeft(280));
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
    content.removeFromTop(4);
    mtcStatusLabel.setBounds(content.removeFromTop(22));
    content.removeFromTop(8);
    {
      auto pfRow = content.removeFromTop(24);
      preflightToggle.setBounds(pfRow.removeFromLeft(120));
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
    content.removeFromTop(8);

    syncBounds = content.removeFromTop(140);
    auto sync = syncBounds.reduced(12);
    syncCaption.setBounds(sync.removeFromTop(20));
    auto row = sync.removeFromTop(28);
    syncSourceCaption.setBounds(row.removeFromLeft(48));
    syncSourceBox.setBounds(row.removeFromLeft(100));
    row.removeFromLeft(16);
    frameRateCaption.setBounds(row.removeFromLeft(100));
    frameRateBox.setBounds(row.removeFromLeft(110));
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
  }
  else
  {
    syncBounds = {};
  }
}

void SettingsView::refresh(int sampleRate, int bufferSize, const juce::StringArray& deviceNames)
{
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

  devices = deviceNames;
  if (devices.isEmpty())
    devices.add("(nenhum dispositivo detectado)");

  deviceList.updateContent();
  deviceList.repaint();
  repaint();
}

void SettingsView::setPreflightLines(const juce::StringArray& lines,
                                     const juce::StringArray& cueIds)
{
  const bool same = preflightLines == lines && preflightCueIds == cueIds;
  preflightLines = lines;
  preflightCueIds = cueIds;
  if (preflightLines.isEmpty())
    preflightBody.setText(cuedeck::u8s(u8"Preflight: sem avisos."), juce::dontSendNotification);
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
  secondaryStatusLabel.setText(cuedeck::u8s(u8"Saída secundária: ") + value,
                               juce::dontSendNotification);
}

void SettingsView::setMidiInputDevices(const juce::StringArray& names,
                                       const juce::StringArray& ids,
                                       const juce::String& selectedId)
{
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

  midiInputBox.setSelectedId(selectedItemId, juce::dontSendNotification);
}

void SettingsView::setMidiOutputDevices(const juce::StringArray& names,
                                        const juce::StringArray& ids,
                                        const juce::String& selectedId)
{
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

  midiOutputBox.setSelectedId(selectedItemId, juce::dontSendNotification);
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
  midiClockOutToggle.setToggleState(enabled, juce::dontSendNotification);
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
  using namespace tokens;
  syncLocked = locked;
  lockStatusLabel.setText(locked
                            ? cuedeck::u8s(u8"LOCK (frame LTC fixture — sem HW)")
                            : cuedeck::u8s(u8"sem lock HW (TC interno)"),
                          juce::dontSendNotification);
  lockStatusLabel.setTooltip(locked
                               ? cuedeck::u8s(u8"LOCK = frame LTC aplicado (fixture/software). Não certifica LTC/MTC físico.")
                               : cuedeck::u8s(u8"TC interno; o tick não inventa LOCK. Sem certificação de hardware."));
  lockStatusLabel.setColour(juce::Label::textColourId, locked ? playing : warning);
  lockStatusLabel.setColour(juce::Label::backgroundColourId,
                            locked ? playing.withAlpha(0.18f) : warning.withAlpha(0.18f));
  repaint();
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
  const int row = deviceList.getSelectedRow();
  if (juce::isPositiveAndBelow(row, devices.size()))
    return devices[row];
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

void SettingsView::selectSection(Section next)
{
  section = next;
  styleNavButton(geralButton, section == Section::Geral);
  styleNavButton(audioButton, section == Section::Audio);
  updateSectionVisibility();
  resized();
  repaint();
}

void SettingsView::setRecentProjects(const juce::StringArray& paths)
{
  recentPaths = paths;
  recentBox.clear(juce::dontSendNotification);
  int id = 1;
  for (const auto& p : recentPaths)
  {
    recentBox.addItem(juce::File(p).getFileName() + " — " + p, id++);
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
  const bool audio = section == Section::Audio;
  const bool geral = section == Section::Geral;
  projectNameCaption.setVisible(geral);
  projectNameEditor.setVisible(geral);
  recentCaption.setVisible(geral);
  recentBox.setVisible(geral);
  openRecentButton.setVisible(geral);
  clearRecentButton.setVisible(geral);
  resetDemoButton.setVisible(geral);
  resetBlankButton.setVisible(geral);
  exportDiagButton.setVisible(geral);
  exportCueSheetButton.setVisible(geral);
  exportMidiMapButton.setVisible(geral);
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
  deviceList.setVisible(audio);
  clockNote.setVisible(audio);
  secondaryStatusLabel.setVisible(audio);
  midiMapNote.setVisible(audio);
  oscStatusLabel.setVisible(audio);
  midiInputCaption.setVisible(audio);
  midiInputBox.setVisible(audio);
  midiOutputCaption.setVisible(audio);
  midiOutputBox.setVisible(audio);
  midiInputStatusLabel.setVisible(audio);
  midiLearnCaption.setVisible(audio);
  midiLearnCommandBox.setVisible(audio);
  midiLearnStartButton.setVisible(audio);
  midiLearnCancelButton.setVisible(audio);
  midiLearnStatusLabel.setVisible(audio);
  midiClockStatusLabel.setVisible(audio);
  midiClockOutToggle.setVisible(audio);
  midiClockOutStartButton.setVisible(audio);
  midiClockOutContinueButton.setVisible(audio);
  midiClockOutStopButton.setVisible(audio);
  mtcStatusLabel.setVisible(audio);
  preflightToggle.setVisible(audio);
  jumpPreflightCueButton.setVisible(audio);
  preflightBody.setVisible(audio && preflightOpen);
  masterRecordCaption.setVisible(audio);
  masterRecordStatusLabel.setVisible(audio);
  startMasterRecordButton.setVisible(audio);
  stopMasterRecordButton.setVisible(audio);
  cancelMasterRecordButton.setVisible(audio);
  syncCaption.setVisible(audio);
  syncSourceCaption.setVisible(audio);
  syncSourceBox.setVisible(audio);
  frameRateCaption.setVisible(audio);
  frameRateBox.setVisible(audio);
  syncCosmeticNote.setVisible(audio);
  lockStatusLabel.setVisible(audio);
  clockLossCaption.setVisible(audio);
  clockLossPolicyBox.setVisible(audio);
  clockLossStatusLabel.setVisible(audio);
}

void SettingsView::styleNavButton(juce::TextButton& button, bool active)
{
  using namespace tokens;
  button.setColour(juce::TextButton::buttonColourId, active ? accent : surface);
  button.setColour(juce::TextButton::textColourOffId, active ? background : text);
}

int SettingsView::DeviceListModel::getNumRows()
{
  return owner.devices.size();
}

void SettingsView::DeviceListModel::paintListBoxItem(int rowNumber, juce::Graphics& g,
                                                    int width, int height, bool rowIsSelected)
{
  using namespace tokens;
  if (! juce::isPositiveAndBelow(rowNumber, owner.devices.size()))
    return;

  if (rowIsSelected)
  {
    g.setColour(accent.withAlpha(0.25f));
    g.fillRect(0, 0, width, height);
  }

  g.setColour(text);
  g.setFont(SettingsView::segoe(12.0f));
  g.drawText(owner.devices[rowNumber], 10, 0, width - 20, height, juce::Justification::centredLeft);
}
}

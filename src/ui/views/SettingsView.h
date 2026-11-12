#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/Utf8.h"

#include <functional>

namespace cuedeck::ui
{
/** Configurações: secções Geral/Áudio, dispositivos, sync LTC e Aplicar/Cancelar. */
class SettingsView final : public juce::Component
{
public:
  SettingsView();
  ~SettingsView() override = default;

  void paint(juce::Graphics& g) override;
  void resized() override;

  std::function<void(int sampleRate, int bufferSize)> onApply;
  std::function<void()> onCancel;
  std::function<void()> onStartMasterRecording;
  std::function<void()> onStopMasterRecording;
  std::function<void()> onCancelMasterRecording;
  std::function<void(int commandId)> onMidiLearnStart; // 1=Go 2=Stop 3=Panic 4=Pause
  std::function<void()> onMidiLearnCancel;
  std::function<void(bool enabled)> onMidiClockOutToggle;
  std::function<void()> onMidiClockOutStart;
  std::function<void()> onMidiClockOutContinue;
  std::function<void()> onMidiClockOutStop;
  std::function<void(const juce::String& policyId)> onPrimaryClockLossPolicyChanged;
  std::function<void()> onExportDiagnostic;
  std::function<void()> onExportCueSheet;
  std::function<void()> onExportMidiMap;
  std::function<void()> onCopyProjectPath;
  std::function<void()> onRestoreBackup;
  std::function<void()> onRelinkMedia;
  std::function<void()> onCaptureSnapshot;
  std::function<void()> onRemoveLastSnapshot;
  std::function<void()> onPruneOrphanChildren;
  std::function<void()> onClearRecentProjects;
  std::function<void()> onResetDemoProject;
  std::function<void()> onResetBlankProject;
  std::function<void(const juce::String& name)> onProjectNameChanged;
  std::function<void(const juce::File& file)> onOpenRecentProject;
  int getMidiLearnCommandId() const;

  void refresh(int sampleRate, int bufferSize, const juce::StringArray& deviceNames);
  void setMidiInputDevices(const juce::StringArray& names,
                           const juce::StringArray& ids,
                           const juce::String& selectedId);
  void setMidiOutputDevices(const juce::StringArray& names,
                            const juce::StringArray& ids,
                            const juce::String& selectedId);
  void setSyncLocked(bool locked);
  void setSecondaryDeviceStatus(const juce::String& status);
  void setMidiInputStatus(const juce::String& status);
  void setMidiLearnStatus(const juce::String& status, bool learning);
  void setMidiClockStatus(const juce::String& status);
  void setMidiClockOutEnabled(bool enabled, bool running);
  void setMtcStatus(const juce::String& status);
  void setPrimaryClockLossPolicy(const juce::String& policyId);
  void setPrimaryClockLossStatus(const juce::String& status);
  void setRecentProjects(const juce::StringArray& paths);
  void setSnapshotCount(int count);
  void setProjectName(const juce::String& name);
  juce::String getDraftProjectName() const;
  /** Em Espetáculo: cabeçalho lembra que Aplicar/dispositivos estão bloqueados. */
  void setShowLockedHint(bool locked);

  /** Linhas de preflight (+ cueIds opcionais alinhados). Vazio mostra «Preflight: sem avisos.». */
  void setPreflightLines(const juce::StringArray& lines,
                         const juce::StringArray& cueIds = {});
  /** Abre a secção Áudio com o painel Preflight expandido (atalho Ctrl+P). */
  void openPreflightPanel();
  /** Primeira cueId associada a um item de preflight (vazia se nenhuma). */
  juce::String firstPreflightCueId() const;
  void setMasterRecordingStatus(const juce::String& status, bool recording);

  std::function<void()> onJumpFirstPreflightCue;

  int getDraftSampleRate() const;
  int getDraftBufferSize() const;
  double getDraftStopAllFadeSec() const;
  void setStopAllFadeSec(double sec);
  juce::String getSelectedDeviceName() const;
  juce::String getSelectedMidiInputId() const;
  juce::String getSelectedMidiInputName() const;
  juce::String getSelectedMidiOutputId() const;
  juce::String getSelectedMidiOutputName() const;

private:
  enum class Section
  {
    Geral,
    Audio
  };

  Section section { Section::Audio };
  /** Arranca desbloqueado: LOCK só após setFromLtcFrame (fixture), como o TimecodeClock. */
  bool syncLocked { false };
  /** Espetáculo: edição estrutural (dispositivos, Learn, Aplicar, …). */
  bool structureLocked { false };
  juce::StringArray devices;

  juce::Label titleLabel;
  juce::TextButton geralButton { "Geral" };
  juce::TextButton audioButton { cuedeck::u8s(u8"Áudio") };
  juce::Label projectNameCaption;
  juce::TextEditor projectNameEditor;
  juce::Label recentCaption;
  juce::ComboBox recentBox;
  juce::TextButton openRecentButton { cuedeck::u8s(u8"Abrir recente") };
  juce::TextButton exportDiagButton { cuedeck::u8s(u8"Exportar diagnóstico") };
  juce::TextButton exportCueSheetButton { cuedeck::u8s(u8"Exportar folha de cues") };
  juce::TextButton exportMidiMapButton { cuedeck::u8s(u8"Exportar mapa MIDI") };
  juce::TextButton copyProjectPathButton { cuedeck::u8s(u8"Copiar caminho do projecto") };
  juce::TextButton restoreBackupButton { cuedeck::u8s(u8"Restaurar backup .bak") };
  juce::TextButton relinkMediaButton { cuedeck::u8s(u8"Religar media…") };
  juce::TextButton captureSnapshotButton { cuedeck::u8s(u8"Capturar snapshot (gains)") };
  juce::TextButton removeLastSnapshotButton { cuedeck::u8s(u8"Remover último snapshot") };
  juce::TextButton pruneOrphansButton { cuedeck::u8s(u8"Limpar filhos órfãos") };
  juce::TextButton clearRecentButton { cuedeck::u8s(u8"Limpar recentes") };
  juce::TextButton resetDemoButton { cuedeck::u8s(u8"Carregar demo") };
  juce::TextButton resetBlankButton { cuedeck::u8s(u8"Projecto vazio") };
  juce::Label snapshotCountLabel;
  juce::StringArray recentPaths;

  juce::Label sampleRateCaption;
  juce::ComboBox sampleRateBox;
  juce::Label bufferCaption;
  juce::ComboBox bufferBox;
  juce::Label stopFadeCaption;
  juce::ComboBox stopFadeBox;
  juce::Label devicesCaption;
  juce::ListBox deviceList { "Dispositivos" };
  juce::Label clockNote;
  juce::Label secondaryStatusLabel;
  juce::Label midiMapNote;
  juce::Label oscStatusLabel;
  juce::Label midiInputCaption;
  juce::ComboBox midiInputBox;
  juce::StringArray midiInputIds;
  juce::StringArray midiInputNames;
  juce::Label midiInputStatusLabel;
  juce::Label midiOutputCaption;
  juce::ComboBox midiOutputBox;
  juce::StringArray midiOutputIds;
  juce::StringArray midiOutputNames;
  juce::Label midiLearnCaption;
  juce::ComboBox midiLearnCommandBox;
  juce::TextButton midiLearnStartButton { cuedeck::u8s(u8"Aprender") };
  juce::TextButton midiLearnCancelButton { cuedeck::u8s(u8"Cancelar Learn") };
  juce::Label midiLearnStatusLabel;
  juce::Label midiClockStatusLabel;
  juce::ToggleButton midiClockOutToggle { cuedeck::u8s(u8"Clock OUT") };
  juce::TextButton midiClockOutStartButton { cuedeck::u8s(u8"Iniciar Clock") };
  juce::TextButton midiClockOutContinueButton { cuedeck::u8s(u8"Continuar") };
  juce::TextButton midiClockOutStopButton { cuedeck::u8s(u8"Parar Clock") };
  juce::Label mtcStatusLabel;
  juce::TextButton preflightToggle;
  juce::TextButton jumpPreflightCueButton { cuedeck::u8s(u8"Ir à 1.ª cue") };
  juce::Label preflightBody;
  juce::StringArray preflightLines;
  juce::StringArray preflightCueIds;
  bool preflightOpen { true };
  juce::Label masterRecordCaption;
  juce::Label masterRecordStatusLabel;
  juce::TextButton startMasterRecordButton { cuedeck::u8s(u8"Gravar master") };
  juce::TextButton stopMasterRecordButton { cuedeck::u8s(u8"Parar") };
  juce::TextButton cancelMasterRecordButton { cuedeck::u8s(u8"Cancelar toma") };

  juce::Label syncCaption;
  juce::Label syncSourceCaption;
  juce::ComboBox syncSourceBox;
  juce::Label frameRateCaption;
  juce::ComboBox frameRateBox;
  juce::Label syncCosmeticNote;
  juce::Label lockStatusLabel;
  juce::Label clockLossCaption;
  juce::ComboBox clockLossPolicyBox;
  juce::Label clockLossStatusLabel;

  juce::TextButton cancelButton { "Cancelar" };
  juce::TextButton applyButton { "Aplicar" };

  class DeviceListModel final : public juce::ListBoxModel
  {
  public:
    explicit DeviceListModel(SettingsView& owner) : owner(owner) {}
    int getNumRows() override;
    void paintListBoxItem(int rowNumber, juce::Graphics& g,
                          int width, int height, bool rowIsSelected) override;

  private:
    SettingsView& owner;
  };

  DeviceListModel deviceModel { *this };
  juce::Rectangle<int> navBounds;
  juce::Rectangle<int> contentBounds;
  juce::Rectangle<int> syncBounds;

  void selectSection(Section next);
  void updateSectionVisibility();
  void styleNavButton(juce::TextButton& button, bool active);
  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsView)
};
}

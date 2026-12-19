#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "app/Utf8.h"
#include "control/KeyBindingStore.h"
#include "persistence/ProjectStore.h"
#include "ui/views/ShortcutsSettingsPanel.h"

#include <array>
#include <functional>

namespace cuedeck::ui
{
/** Configurações: abas horizontais Geral / Áudio / Remoto / Atalhos / MIDI / Sync. */
class SettingsView final : public juce::Component
{
public:
  SettingsView();
  ~SettingsView() override;

  void paint(juce::Graphics& g) override;
  void resized() override;

  std::function<void(int sampleRate, int bufferSize)> onApply;
  std::function<void()> onCancel;
  /** Áudio/MIDI/dispositivos: pedido de commit imediato (auto-aplicar + guardar). */
  std::function<void()> onDraftCommit;
  std::function<void()> onStartMasterRecording;
  std::function<void()> onStopMasterRecording;
  std::function<void()> onCancelMasterRecording;
  /** Tom de teste (só Ensaio): kind = sine|pink|white|soundcheck; frequencyHz só para seno. */
  std::function<void(bool start, const juce::String& kind, double gainDb, double frequencyHz)> onTestToneChanged;
  /** Frequência da senoide em Hz — aplicada em tempo real enquanto o tom toca. */
  std::function<void(double frequencyHz)> onTestToneFrequencyChanged;
  void setTestToneStatus(bool running, bool allowed, const juce::String& detail = {});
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
  std::function<void(bool enabled)> onAutoSaveEnabledChanged;
  std::function<void(int minutes)> onAutoSaveIntervalChanged;
  std::function<void(const juce::String& mode)> onMediaIngestModeChanged;
  /** key: geral|audio|remoto|atalhos|midi|sync — hex RRGGBB. */
  std::function<void(const juce::String& sectionKey, const juce::String& colourHex)> onSectionColourChanged;
  void setAutoSaveState(bool enabled, int intervalMinutes);
  void setMediaIngestMode(const juce::String& mode);
  void setSectionColours(const juce::String& geral,
                         const juce::String& audio,
                         const juce::String& remoto,
                         const juce::String& atalhos,
                         const juce::String& midi,
                         const juce::String& sync);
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
  /** Idioma da UI (código pt-PT / en-US / …). Persistido em AppPreferences. */
  std::function<void(const juce::String& languageCode)> onUiLanguageChanged;
  void setUiLanguage(const juce::String& languageCode);
  /** Recarrega rótulos após mudança de idioma. */
  void retranslate();
  int getMidiLearnCommandId() const;

  void refresh(int sampleRate, int bufferSize, const juce::StringArray& deviceNames);
  void setDeviceSlots(const std::vector<cuedeck::persistence::DeviceSlotDefinition>& slots,
                      const juce::StringArray& slotStatuses);
  std::vector<cuedeck::persistence::DeviceSlotDefinition> getDraftDeviceSlots() const;
  /** Após Aplicar/Cancelar: permite o próximo refreshAll carregar o modelo. */
  void clearDraftDirty() noexcept { draftDirty = false; }
  bool isDraftDirty() const noexcept { return draftDirty; }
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

  /** Linhas do preflight check (+ cueIds opcionais). Vazio mostra «Preflight check: sem avisos.». */
  void setPreflightLines(const juce::StringArray& lines,
                         const juce::StringArray& cueIds = {});
  /** Abre a secção Áudio com o painel Preflight check expandido (atalho Ctrl+P). */
  void openPreflightPanel();
  /** Secção Áudio activa; opcionalmente faz scroll ao patch de saídas (ex. atalho Saídas). */
  void openAudioSection(bool scrollToRoutingOutputs = false);
  bool isAudioSectionActive() const noexcept { return section == Section::Audio; }
  bool isMidiSectionActive() const noexcept { return section == Section::Midi; }
  bool isRemotoSectionActive() const noexcept { return section == Section::Remoto; }
  bool isAtalhosSectionActive() const noexcept { return section == Section::Atalhos; }
  /** Liga o store de atalhos da sessão (máquina/utilizador). */
  void setKeyBindingStore(cuedeck::control::KeyBindingStore* store);
  std::function<void()> onKeyBindingsChanged;
  /** Indicador leve enquanto dados pesados (dispositivos / preflight / QR) carregam. */
  void setBusyLoading(bool busy, const juce::String& message = {});
  /** Pedido ao host para carregar dados pesados do separador activo (async). */
  std::function<void(const juce::String& sectionId)> onRequestHeavyRefresh;
  void setRoutingPanel(juce::Component* panel);
  /** Primeira cueId associada a um item de preflight (vazia se nenhuma). */
  juce::String firstPreflightCueId() const;
  void setMasterRecordingStatus(const juce::String& status, bool recording);

  std::function<void()> onJumpFirstPreflightCue;

  /** Controlo remoto HTTP — aplica de imediato (não passa por Aplicar/draftDirty). */
  std::function<void(bool enabled)> onRemoteControlEnabledChanged;
  std::function<void(const juce::String& bindAddress)> onRemoteControlBindAddressChanged;
  std::function<void()> onRemoteControlRegenerateToken;
  std::function<void(const juce::String& ip)> onRemoteControlBlockClient;
  std::function<void(const juce::String& ip)> onRemoteControlUnblockClient;
  /** Reserva 2.º PC: role = off|principal|reserva, host, porto. */
  std::function<void(const juce::String& role, const juce::String& host, int port)> onFailoverApply;
  std::function<void()> onFailoverTakeover;
  /** Nota / título e aviso de fim na página de produção (AppPreferences) — só no «Enviar». */
  std::function<void(const juce::String& text)> onProductionPageMessageChanged;
  std::function<void(const juce::String& text)> onProductionEndingWarnTextChanged;
  /** Pré-definições de cues novas (AppPreferences). */
  std::function<void(const juce::String& transition, double fadeInSec, double fadeOutSec,
                     double gainDb, bool loop)> onCueDefaultsChanged;
  void setProductionPageMessages(const juce::String& pageMessage,
                                 const juce::String& endingWarnText);
  void setCueDefaults(const juce::String& transition, double fadeInSec, double fadeOutSec,
                      double gainDb, bool loop);
  /** Lê os controlos de pré-definições e chama onCueDefaultsChanged (gravação imediata). */
  void commitCueDefaults();
  void setFailoverStatus(const juce::String& status);
  void setRemoteControlStatus(bool running,
                              const juce::StringArray& networkAddresses,
                              const juce::String& bindAddress,
                              const juce::String& url,
                              const juce::String& status,
                              int activeClients,
                              const juce::StringArray& clientRows,
                              const juce::Image& qr,
                              const juce::String& productionUrl = {},
                              const juce::Image& productionQr = {});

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
    Audio,
    Midi,
    Remoto,
    Sync,
    Atalhos
  };

  Section section { Section::Geral };
  bool routingPanelAttached { false };
  bool audioHeavyReady { false };
  bool remotoHeavyReady { false };
  /** Arranca desbloqueado: LOCK só após setFromLtcFrame (fixture), como o TimecodeClock. */
  bool syncLocked { false };
  /** Espetáculo: edição estrutural (dispositivos, Learn, Aplicar, …). */
  bool structureLocked { false };
  /** true enquanto o utilizador edita — o timer refreshAll não pode reescrever o rascunho. */
  bool draftDirty { false };
  juce::StringArray devices;
  juce::Viewport contentViewport;
  juce::Component formHost;

  juce::Label titleLabel;
  juce::Label loadingLabel;
  juce::TextButton geralButton;
  juce::TextButton audioButton;
  juce::TextButton midiButton;
  juce::TextButton remoteNavButton;
  juce::TextButton syncNavButton;
  juce::TextButton atalhosNavButton;
  ShortcutsSettingsPanel shortcutsPanel;
  /** Aviso Sync (item 11): timecode numa versão futura. */
  juce::Label syncFutureBanner;
  juce::Label sectionHintLabel;
  juce::Label projectNameCaption;
  juce::TextEditor projectNameEditor;
  juce::Label languageCaption;
  juce::ComboBox languageBox;
  juce::StringArray languageCodes;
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
  juce::ToggleButton autoSaveToggle { cuedeck::u8s(u8"Auto-save") };
  juce::Label autoSaveHelpLabel;
  juce::Label autoSaveIntervalCaption;
  juce::ComboBox autoSaveIntervalBox;
  juce::Label sectionColoursCaption;
  juce::Label sectionColoursHelpLabel;
  juce::TextButton sectionColourGeralBtn;
  juce::TextButton sectionColourAudioBtn;
  juce::TextButton sectionColourRemotoBtn;
  juce::TextButton sectionColourAtalhosBtn;
  juce::TextButton sectionColourMidiBtn;
  juce::TextButton sectionColourSyncBtn;
  juce::String sectionColourGeralHex { "39BFD0" };
  juce::String sectionColourAudioHex { "5B8DEF" };
  juce::String sectionColourRemotoHex { "54C78A" };
  juce::String sectionColourAtalhosHex { "E6B45D" };
  juce::String sectionColourMidiHex { "A78BFA" };
  juce::String sectionColourSyncHex { "A9B5C4" };
  juce::Label mediaIngestCaption;
  juce::ComboBox mediaIngestBox;
  juce::Label snapshotCountLabel;
  juce::StringArray recentPaths;

  juce::Label sampleRateCaption;
  juce::ComboBox sampleRateBox;
  juce::Label bufferCaption;
  juce::ComboBox bufferBox;
  juce::Label stopFadeCaption;
  juce::ComboBox stopFadeBox;
  juce::Label devicesCaption;
  juce::Label clockNote;
  struct SlotRowUi
  {
    SlotRowUi()
      : enable(cuedeck::u8s(u8"Activo")),
        device("slot-device"),
        master("Master clock")
    {
    }
    juce::ToggleButton enable;
    juce::ComboBox device;
    juce::ToggleButton master;
    juce::Label status;
  };
  std::array<SlotRowUi, cuedeck::persistence::kMaxDeviceSlots> slotRows;
  juce::Label secondaryStatusLabel;
  juce::Label routingOutputsCaption;
  juce::Component* routingPanel { nullptr };
  juce::Label midiMapNote;
  juce::Label oscStatusLabel;
  juce::Label remoteCaption;
  juce::Label failoverNoteLabel;
  juce::ComboBox failoverRoleBox;
  juce::TextEditor failoverHostEditor;
  juce::ComboBox failoverPortBox;
  juce::TextButton failoverApplyButton { cuedeck::u8s(u8"Aplicar reserva") };
  juce::TextButton failoverTakeoverButton { cuedeck::u8s(u8"Takeover") };
  juce::Label failoverStatusLabel;
  juce::ToggleButton remoteEnableToggle { cuedeck::u8s(u8"Servidor HTTP activo") };
  juce::Label remoteIpCaption;
  juce::ComboBox remoteIpBox;
  juce::StringArray remoteIpAddresses;
  juce::Label remoteUrlLabel;
  juce::Label remoteStatusLabel;
  juce::Label remoteClientsLabel;
  juce::ComboBox remoteClientsBox;
  juce::StringArray remoteClientIps;
  juce::TextButton remoteBlockButton { cuedeck::u8s(u8"Bloquear IP") };
  juce::TextButton remoteUnblockButton { cuedeck::u8s(u8"Desbloquear") };
  juce::TextButton remoteRegenTokenButton { cuedeck::u8s(u8"Novo link secreto") };
  juce::Label remoteSecurityNote;
  juce::ImageComponent remoteQrImage;
  juce::Label remoteQrHintLabel;
  juce::Label productionUrlLabel;
  juce::ImageComponent productionQrImage;
  juce::Label productionQrHintLabel;
  juce::Label productionPageMsgCaption;
  juce::TextEditor productionPageMsgEditor;
  juce::TextButton productionPageMsgSendBtn { cuedeck::u8s(u8"Enviar") };
  juce::Label productionEndingWarnCaption;
  juce::TextEditor productionEndingWarnEditor;
  juce::TextButton productionEndingWarnSendBtn { cuedeck::u8s(u8"Enviar") };
  juce::TextButton remoteCopyUrlBtn { cuedeck::u8s(u8"Copiar link") };
  juce::TextButton remoteShareEmailBtn { cuedeck::u8s(u8"Email") };
  juce::TextButton remoteShareWhatsAppBtn { cuedeck::u8s(u8"WhatsApp") };
  juce::TextButton productionCopyUrlBtn { cuedeck::u8s(u8"Copiar link") };
  juce::TextButton productionShareEmailBtn { cuedeck::u8s(u8"Email") };
  juce::TextButton productionShareWhatsAppBtn { cuedeck::u8s(u8"WhatsApp") };
  juce::Label cueDefaultsCaption;
  juce::Label cueDefaultsTransitionCaption;
  juce::ComboBox cueDefaultsTransitionBox;
  juce::Label cueDefaultsFadeInCaption;
  juce::TextEditor cueDefaultsFadeInEditor;
  juce::Label cueDefaultsFadeOutCaption;
  juce::TextEditor cueDefaultsFadeOutEditor;
  juce::Label cueDefaultsGainCaption;
  juce::TextEditor cueDefaultsGainEditor;
  juce::ToggleButton cueDefaultsLoopToggle { cuedeck::u8s(u8"Loop por omissão") };
  juce::TextButton cueDefaultsApplyBtn { cuedeck::u8s(u8"Guardar pré-definições") };
  juce::String remoteShareUrlCached;
  juce::String productionShareUrlCached;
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
  juce::Label testToneCaption;
  juce::Label testToneStatusLabel;
  juce::ComboBox testToneKindBox;
  juce::ComboBox testToneGainBox;
  juce::ComboBox testToneChannelBox;
  juce::Label testToneFreqCaption;
  juce::Slider testToneFreqSlider; // kHz (0,02 … 20)
  juce::Label testToneFreqValueLabel;
  juce::TextButton testToneStartButton { cuedeck::u8s(u8"Iniciar") };
  juce::TextButton testToneStopButton { cuedeck::u8s(u8"Parar") };
  void syncTestToneFreqVisibility();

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

  juce::Rectangle<int> navBounds;
  juce::Rectangle<int> contentBounds;
  juce::Rectangle<int> syncBounds;

  void selectSection(Section next);
  void updateSectionVisibility();
  void updateSectionHint();
  void styleNavButton(juce::TextButton& button, bool active);
  void applySectionColourChip(juce::TextButton& button, const juce::String& hex, const juce::String& label);
  void pickSectionColour(const juce::String& sectionKey, juce::String& hexStore, juce::TextButton& chip);
  juce::Colour colourFromSectionHex(const juce::String& hex) const;
  static juce::String sectionHintText(Section section);
  void rebuildSlotDeviceMenus();
  void syncMasterExclusive(int masterIndex);
  void markDraftDirty();
  void wireDraftDirtyCallbacks();
  void layoutFormHost();
  static juce::Font segoe(float height, int style = juce::Font::plain);

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SettingsView)
};
}

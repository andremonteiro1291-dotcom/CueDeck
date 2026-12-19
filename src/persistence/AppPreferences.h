#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::persistence
{
/**
 * Preferências da app (máquina/utilizador), fora do .cuedeck.
 * Ficheiro: %APPDATA%\CueDeck\app-preferences.json
 */
class AppPreferences
{
public:
  void load();
  void save() const;

  bool autoSaveEnabled = false;
  /** Intervalo em minutos (mínimo 1). */
  int autoSaveIntervalMinutes = 5;
  /** Código BCP-47 simplificado (ex. pt-PT, en-US). */
  juce::String uiLanguage { "pt-PT" };
  /**
   * Como gravar média nas cues:
   * - link: caminho absoluto no sítio original (defeito)
   * - copy: copiar para a pasta media do projecto
   * - move: mover para a pasta media do projecto
   */
  juce::String mediaIngestMode { "link" };

  /** Cores das abas de Definições (hex RRGGBB, sem #) — item 11. */
  juce::String sectionColourGeral { "39BFD0" };
  juce::String sectionColourAudio { "5B8DEF" };
  juce::String sectionColourRemoto { "54C78A" };
  juce::String sectionColourAtalhos { "E6B45D" };
  juce::String sectionColourMidi { "A78BFA" };
  juce::String sectionColourSync { "A9B5C4" };

  /**
   * Nota / título sempre visível na página de produção (equipa).
   * Vazio = banner oculto.
   */
  juce::String productionPageMessage;
  /**
   * Texto do aviso de fim de cue na página de produção.
   * Omissão: mensagem pt-PT padrão.
   */
  juce::String productionEndingWarnText;

  /** Servidor HTTP remoto activo ao arrancar (defeito: true). */
  bool remoteControlEnabled = true;

  /**
   * Pré-definições para cues áudio novas (aplicadas na criação).
   * transition: Manual | AutoContinue | AutoFollow | Time
   */
  juce::String defaultCueTransition { "Manual" };
  double defaultCueFadeInSec = 0.0;
  double defaultCueFadeOutSec = 0.0;
  double defaultCueGainDb = 0.0;
  bool defaultCueLoop = false;

  void setAutoSaveEnabled(bool enabled);
  void setAutoSaveIntervalMinutes(int minutes);
  void setUiLanguage(const juce::String& code);
  void setMediaIngestMode(const juce::String& mode);
  void setProductionPageMessage(const juce::String& text);
  void setProductionEndingWarnText(const juce::String& text);
  void setRemoteControlEnabled(bool enabled);
  void setDefaultCueTransition(const juce::String& transition);
  void setDefaultCueFadeInSec(double sec);
  void setDefaultCueFadeOutSec(double sec);
  void setDefaultCueGainDb(double db);
  void setDefaultCueLoop(bool loop);
  /** Mensagem efectiva do aviso de fim (preferência ou omissão). */
  juce::String effectiveProductionEndingWarnText() const;
  /** key: geral|audio|remoto|atalhos|midi|sync */
  void setSectionColour(const juce::String& sectionKey, const juce::String& colourHex);
  juce::String sectionColour(const juce::String& sectionKey) const;

  juce::File preferencesFile() const;
};
}

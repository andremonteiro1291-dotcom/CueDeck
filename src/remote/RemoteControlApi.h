#pragma once

#include "remote/RemoteHttpServer.h"

#include <deque>
#include <functional>
#include <optional>
#include <vector>

namespace cuedeck::remote
{
/** Instantâneo serializável para GET /api/state (montado na message thread). */
struct RemoteVoiceState
{
  juce::String instanceId;
  juce::String cueId;
  juce::String label;
  double elapsedSec = 0.0;
  double remainingSec = 0.0;
  double durationSec = 0.0;
  double progress = 0.0;
  double regionStartSec = 0.0;
  double regionEndSec = 0.0;
  bool playing = false;
  bool paused = false;
  bool loop = false;
};

struct RemoteStandbyInfo
{
  juce::String id;
  juce::String number;
  juce::String name;
  int index = -1;
  double durationSec = -1.0; // <0 → desconhecido
  bool eligible = false;
  juce::String transition;
};

struct RemoteStateSnapshot
{
  static constexpr int kProtocolVersion = 2;

  juce::String protocolVersion { juce::String(kProtocolVersion) };
  juce::String sessionId;
  juce::int64 projectRevision = 1;
  juce::int64 standbyRevision = 1;
  juce::int64 catalogRevision = 1;
  juce::String projectName;
  juce::String mode; // "ensaio" | "espetaculo"
  RemoteStandbyInfo standby;
  int activeVoices = 0;
  bool panicked = false;
  bool generalPause = false;
  juce::String status;
  juce::Array<juce::var> buses;   // {id,name,gainDb,muted}
  juce::Array<juce::var> slots;   // {id,deviceName,enabled,open,master}
  juce::Array<juce::var> cues;    // compat: primeiras cues {id,number,name,...}
  int activeClients = 0;
  std::vector<RemoteVoiceState> voices;
  /** Cronómetro HH:MM:SS se activo; vazio caso contrário. */
  juce::String showStopwatch;
  /** Pads da página actual (controlo remoto). */
  juce::Array<juce::var> pads;
};

struct RemoteCatalogPage
{
  juce::int64 catalogRevision = 1;
  int offset = 0;
  int limit = 0;
  int total = 0;
  juce::Array<juce::var> cues;
};

/** Cue actual (a tocar / em foco) para a vista de produção só de leitura. */
struct RemoteProductionCurrent
{
  juce::String id;
  juce::String number;
  juce::String name;
  juce::String type;
  double elapsedSec = 0.0;
  double remainingSec = 0.0;
  double durationSec = -1.0;
  bool playing = false;
  bool paused = false;
  bool present = false;
};

/**
 * Próxima cue (standby) + indicação de arranque.
 * startsMode: "manual" | "countdown" | "unknown"
 * startsInSec só válido quando startsMode == "countdown".
 */
struct RemoteProductionNext
{
  juce::String id;
  juce::String number;
  juce::String name;
  juce::String type;
  juce::String transition;
  double durationSec = -1.0;
  double startsInSec = -1.0;
  juce::String startsMode { "unknown" };
  bool present = false;
};

/** Instantâneo GET /api/production — lista + actual + próxima (sem controlos). */
struct RemoteProductionSnapshot
{
  juce::String protocolVersion { juce::String(RemoteStateSnapshot::kProtocolVersion) };
  juce::String sessionId;
  juce::int64 projectRevision = 1;
  juce::int64 catalogRevision = 1;
  juce::String projectName;
  juce::String mode;
  /** Cronómetro de Espetáculo (texto M:SS / H:MM:SS); vazio se ainda não arrancou. */
  juce::String showStopwatch;
  bool showStopwatchActive = false;
  juce::String status;
  /** Nota / título da equipa (sempre no ecrã se não vazio). */
  juce::String pageMessage;
  /** Texto do aviso de fim de cue (configurável nas Definições). */
  juce::String endingWarnMessage;
  /** Incrementa quando as mensagens de produção mudam (clientes detectam sem F5). */
  juce::int64 prefsRevision = 1;
  bool panicked = false;
  bool generalPause = false;
  RemoteProductionCurrent current;
  RemoteProductionNext next;
  juce::Array<juce::var> cues; // {id,number,name,type,durationSec,eligible,transition}
  int totalCues = 0;
};

/**
 * Rotas sob /r/<token>/ : UI, production, api/state, api/cues, api/command, api/production.
 * Pedidos sem token válido → página 404 HTML (texto fixo, sem revelar API).
 */
class RemoteControlApi
{
public:
  using StateProvider = std::function<RemoteStateSnapshot()>;
  using CatalogProvider = std::function<RemoteCatalogPage(int offset, int limit)>;
  using ProductionProvider = std::function<RemoteProductionSnapshot()>;
  using CommandHandler = std::function<juce::String(const juce::String& command,
                                                    const juce::var& payload)>;

  static constexpr const char* kTokenPathPrefix = "/r/";
  /** Página de produção pública (sem token): `/production`. */
  static constexpr const char* kProductionPath = "/production";
  static constexpr int kMaxCommandIdMemory = 64;
  static constexpr int kMaxBodyBytes = 16 * 1024;
  static constexpr double kGainMinDb = -60.0;
  static constexpr double kGainMaxDb = 12.0;

  void setStateProvider(StateProvider provider);
  void setCatalogProvider(CatalogProvider provider);
  void setProductionProvider(ProductionProvider provider);
  void setCommandHandler(CommandHandler handler);
  void setAccessToken(const juce::String& token);
  juce::String accessToken() const { return accessTokenValue; }
  /** Invalida dedupe de commandId (ex.: regenerar token). */
  void resetCommandDedupe();

  /** Gera token hex de 32 caracteres (imprevisível). */
  static juce::String generateAccessToken();
  /** Path público: /r/<token>/ */
  static juce::String publicPathForToken(const juce::String& token);
  /** Path da vista de produção (sem token): /production */
  static juce::String publicProductionPath() { return juce::String(kProductionPath); }
  /**
   * Se o path começar por /r/<tokenesperado>/..., devolve o resto (ex. "", "api/state").
   * Caso contrário optional vazio.
   */
  static std::optional<juce::String> stripTokenPrefix(const juce::String& path,
                                                      const juce::String& expectedToken);

  HttpResponse handle(const HttpRequest& request) const;
  /** Página HTML 404 (status 404) — texto fixo, estilo alinhado à remote UI. */
  static HttpResponse makeDeniedPage();

  static juce::String embeddedUiHtml();
  static juce::String embeddedUiCss();
  static juce::String embeddedUiJs();
  static juce::String embeddedProductionHtml();
  static juce::String embeddedProductionCss();
  static juce::String embeddedProductionJs();
  static juce::String embeddedDeniedHtml();

private:
  HttpResponse handleState() const;
  HttpResponse handleProduction() const;
  HttpResponse handleCatalog(const juce::String& query) const;
  HttpResponse handleCommand(const juce::String& body) const;
  HttpResponse handleAsset(const juce::String& restLower) const;
  HttpResponse notFound() const;
  bool rememberCommandId(const juce::String& commandId) const;

  StateProvider stateProvider;
  CatalogProvider catalogProvider;
  ProductionProvider productionProvider;
  CommandHandler commandHandler;
  juce::String accessTokenValue;

  mutable juce::CriticalSection dedupeLock;
  mutable std::deque<juce::String> recentCommandIds;
};
}

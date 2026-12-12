#pragma once

#include "remote/RemoteHttpServer.h"

#include <functional>
#include <optional>
#include <vector>

namespace cuedeck::remote
{
/** Instantâneo serializável para GET /api/state (montado na message thread). */
struct RemoteVoiceState
{
  juce::String cueId;
  juce::String label;
  double elapsedSec = 0.0;
  double remainingSec = 0.0;
  bool playing = false;
};

struct RemoteStateSnapshot
{
  juce::String mode; // "ensaio" | "espetaculo"
  juce::String standbyId;
  juce::String standbyNumber;
  juce::String standbyName;
  int standbyIndex = -1;
  int activeVoices = 0;
  bool panicked = false;
  juce::String status;
  juce::Array<juce::var> buses;   // {id,name,gainDb,muted}
  juce::Array<juce::var> slots;   // {id,deviceName,enabled,open,master}
  juce::Array<juce::var> cues;    // {id,number,name} (lista curta)
  int activeClients = 0;
  std::vector<RemoteVoiceState> voices;
  /** Cronómetro HH:MM:SS se activo; vazio caso contrário. */
  juce::String showStopwatch;
};

/**
 * Rotas sob /r/<token>/ : UI, api/state, api/command.
 * Pedidos sem token válido → página 404 HTML (texto fixo, sem revelar API).
 */
class RemoteControlApi
{
public:
  using StateProvider = std::function<RemoteStateSnapshot()>;
  using CommandHandler = std::function<juce::String(const juce::String& command,
                                                    const juce::var& payload)>;

  static constexpr const char* kTokenPathPrefix = "/r/";

  void setStateProvider(StateProvider provider);
  void setCommandHandler(CommandHandler handler);
  void setAccessToken(const juce::String& token);
  juce::String accessToken() const { return accessTokenValue; }

  /** Gera token hex de 32 caracteres (imprevisível). */
  static juce::String generateAccessToken();
  /** Path público: /r/<token>/ */
  static juce::String publicPathForToken(const juce::String& token);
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
  static juce::String embeddedDeniedHtml();

private:
  HttpResponse handleState() const;
  HttpResponse handleCommand(const juce::String& body) const;
  HttpResponse notFound() const;

  StateProvider stateProvider;
  CommandHandler commandHandler;
  juce::String accessTokenValue;
};
}

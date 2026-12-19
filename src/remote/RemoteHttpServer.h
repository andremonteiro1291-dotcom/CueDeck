#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <functional>
#include <map>
#include <set>
#include <vector>

namespace cuedeck::remote
{
struct HttpRequest
{
  juce::String method;
  juce::String path;
  juce::String query;
  juce::String body;
  juce::String contentType;
  juce::String authorization;
  juce::String cookie;
  juce::String host;
  juce::String origin;
  juce::String clientIp;
};

struct HttpResponse
{
  int statusCode = 200;
  juce::String contentType { "text/plain; charset=utf-8" };
  juce::String body;
};

/** Cliente visto recentemente (poll HTTP). */
struct RemoteClientInfo
{
  juce::String ip;
  juce::int64 lastSeenMs = 0;
  bool blocked = false;
  bool active = false;
};

/**
 * Servidor HTTP/1.1 mínimo (listen/accept) em thread própria.
 * Bind num IP escolhido (127.0.0.1 ou interface LAN); URL/QR usam o mesmo IP.
 * Conta clientes activos por IP (janela de actividade) e permite bloquear IPs.
 * Não finge estar activo sem bind real.
 */
class RemoteHttpServer final : private juce::Thread
{
public:
  using RequestHandler = std::function<HttpResponse(const HttpRequest&)>;
  using DeniedPageFactory = std::function<HttpResponse()>;

  /** Janela em que um IP com pedidos recentes conta como «ligado». */
  static constexpr int kActiveClientWindowMs = 5000;

  RemoteHttpServer();
  ~RemoteHttpServer() override;

  void setRequestHandler(RequestHandler handler);
  /** Página 404 HTML para IPs bloqueados / respostas de negação no servidor. */
  void setDeniedPageFactory(DeniedPageFactory factory);

  /** IPv4 detectados: 127.0.0.1 + interfaces LAN (exclui 0.0.0.0 e link-local). */
  static juce::StringArray listNetworkAddresses();
  /** Preferência inicial: primeiro IP LAN, senão loopback. */
  static juce::String defaultBindAddress();

  /**
   * Bind + start no address (ex. 192.168.1.10 ou 127.0.0.1).
   * O mesmo endereço entra no URL público / QR.
   */
  bool start(int port, const juce::String& bindAddress, juce::String& error);
  void stop();

  bool isRunning() const noexcept { return running.load(std::memory_order_acquire); }
  int boundPort() const noexcept { return portNumber.load(std::memory_order_acquire); }
  juce::String bindHost() const;
  juce::String publicHost() const;
  juce::String publicUrl() const;
  bool isLoopbackOnly() const;

  int activeConnectionCount() const noexcept { return openConnections.load(std::memory_order_acquire); }
  int activeClientCount() const;
  std::vector<RemoteClientInfo> listClients() const;

  void blockClient(const juce::String& ip);
  void unblockClient(const juce::String& ip);
  bool isClientBlocked(const juce::String& ip) const;
  juce::StringArray blockedClients() const;

private:
  void run() override;
  void handleClient(std::unique_ptr<juce::StreamingSocket> client);
  void noteClientSeen(const juce::String& ip);
  void pruneStaleClients(juce::int64 nowMs);
  static bool parseRequest(const juce::String& raw, HttpRequest& out);
  static void writeResponse(juce::StreamingSocket& client, const HttpResponse& response);

  RequestHandler handler;
  DeniedPageFactory deniedPageFactory;
  juce::StreamingSocket listener;
  juce::CriticalSection handlerLock;
  juce::CriticalSection clientsLock;
  std::map<juce::String, juce::int64> lastSeenByIp;
  std::set<juce::String> blockedIps;
  std::atomic<bool> running { false };
  std::atomic<int> portNumber { 0 };
  std::atomic<int> openConnections { 0 };
  juce::String boundHost;
  juce::String advertiseHost;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RemoteHttpServer)
};
}

#include "remote/RemoteHttpServer.h"
#include "app/Utf8.h"

namespace cuedeck::remote
{
namespace
{
constexpr int kAcceptPollMs = 200;
constexpr int kReadTimeoutMs = 3000;
constexpr int kMaxRequestBytes = 64 * 1024;

bool isUsableIpv4(const juce::String& text)
{
  if (text.isEmpty() || text == "0.0.0.0")
    return false;
  if (text.startsWith("169.254."))
    return false;
  return text.containsOnly("0123456789.");
}

juce::String readUntilHeaders(juce::StreamingSocket& client)
{
  juce::MemoryBlock buffer;
  char chunk[1024];
  const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) kReadTimeoutMs;

  while ((int) buffer.getSize() < kMaxRequestBytes)
  {
    const auto remaining = (int) deadline - (int) juce::Time::getMillisecondCounter();
    if (remaining <= 0)
      break;
    const int ready = client.waitUntilReady(true, juce::jmin(remaining, 250));
    if (ready <= 0)
      break;
    const int n = client.read(chunk, (int) sizeof(chunk), false);
    if (n <= 0)
      break;
    buffer.append(chunk, (size_t) n);
    const auto view = juce::String::fromUTF8((const char*) buffer.getData(), (int) buffer.getSize());
    if (view.contains("\r\n\r\n"))
      return view;
  }
  return juce::String::fromUTF8((const char*) buffer.getData(), (int) buffer.getSize());
}

int contentLengthOf(const juce::String& headers)
{
  auto lines = juce::StringArray::fromLines(headers);
  for (auto& line : lines)
  {
    if (line.startsWithIgnoreCase("Content-Length:"))
      return line.fromFirstOccurrenceOf(":", false, false).trim().getIntValue();
  }
  return 0;
}
}

RemoteHttpServer::RemoteHttpServer()
  : juce::Thread("CueDeckRemoteHttp")
{
}

RemoteHttpServer::~RemoteHttpServer()
{
  stop();
}

void RemoteHttpServer::setRequestHandler(RequestHandler next)
{
  const juce::ScopedLock lock(handlerLock);
  handler = std::move(next);
}

void RemoteHttpServer::setDeniedPageFactory(DeniedPageFactory factory)
{
  const juce::ScopedLock lock(handlerLock);
  deniedPageFactory = std::move(factory);
}

juce::StringArray RemoteHttpServer::listNetworkAddresses()
{
  juce::StringArray out;
  out.add("127.0.0.1");

  for (const auto& address : juce::IPAddress::getAllAddresses(false))
  {
    if (address.isNull())
      continue;
    const auto text = address.toString();
    if (! isUsableIpv4(text) || text == "127.0.0.1")
      continue;
    out.addIfNotAlreadyThere(text);
  }

  if (out.size() == 1)
  {
    const auto fallback = juce::IPAddress::getLocalAddress(false).toString();
    if (isUsableIpv4(fallback) && fallback != "127.0.0.1")
      out.add(fallback);
  }
  return out;
}

juce::String RemoteHttpServer::defaultBindAddress()
{
  const auto all = listNetworkAddresses();
  for (const auto& ip : all)
    if (ip != "127.0.0.1")
      return ip;
  return "127.0.0.1";
}

juce::String RemoteHttpServer::bindHost() const
{
  return boundHost;
}

juce::String RemoteHttpServer::publicHost() const
{
  return advertiseHost;
}

bool RemoteHttpServer::isLoopbackOnly() const
{
  return advertiseHost == "127.0.0.1" || boundHost == "127.0.0.1";
}

juce::String RemoteHttpServer::publicUrl() const
{
  if (! isRunning() || advertiseHost.isEmpty())
    return {};
  return "http://" + advertiseHost + ":" + juce::String(boundPort());
}

bool RemoteHttpServer::start(int port, const juce::String& bindAddress, juce::String& error)
{
  stop();

  if (port <= 0 || port > 65535)
  {
    error = cuedeck::u8s(u8"Porto inválido.");
    return false;
  }

  auto address = bindAddress.trim();
  if (address.isEmpty())
    address = defaultBindAddress();

  if (! isUsableIpv4(address) && address != "127.0.0.1")
  {
    error = cuedeck::u8s(u8"Endereço IP inválido para bind.");
    return false;
  }

  // Loopback: bind só em 127.0.0.1. LAN: escuta 0.0.0.0 (todas) e anuncia o IP escolhido no URL/QR.
  // Bind directo a um IP de interface falha com frequência no Windows e fazia o toggle «não responder».
  advertiseHost = address;
  const juce::String listenHost = (address == "127.0.0.1") ? address : juce::String();
  if (! listener.createListener(port, listenHost))
  {
    error = cuedeck::u8s(u8"Não foi possível abrir o porto ") + juce::String(port)
            + (listenHost.isEmpty() ? " (LAN)." : " (localhost).");
    return false;
  }

  boundHost = listenHost.isEmpty() ? "0.0.0.0" : listenHost;
  portNumber.store(port, std::memory_order_release);
  {
    const juce::ScopedLock lock(clientsLock);
    lastSeenByIp.clear();
  }
  running.store(true, std::memory_order_release);
  startThread(juce::Thread::Priority::background);
  return true;
}

void RemoteHttpServer::stop()
{
  running.store(false, std::memory_order_release);
  listener.close();
  stopThread(4000);
  portNumber.store(0, std::memory_order_release);
  openConnections.store(0, std::memory_order_release);
  boundHost.clear();
  advertiseHost.clear();
  const juce::ScopedLock lock(clientsLock);
  lastSeenByIp.clear();
}

void RemoteHttpServer::run()
{
  while (! threadShouldExit() && running.load(std::memory_order_acquire))
  {
    const int ready = listener.waitUntilReady(true, kAcceptPollMs);
    if (ready < 0)
      break;
    if (ready == 0)
      continue;

    std::unique_ptr<juce::StreamingSocket> client(listener.waitForNextConnection());
    if (client == nullptr)
      continue;
    handleClient(std::move(client));
  }
  running.store(false, std::memory_order_release);
}

void RemoteHttpServer::noteClientSeen(const juce::String& ip)
{
  if (ip.isEmpty())
    return;
  const auto now = (juce::int64) juce::Time::getMillisecondCounter();
  const juce::ScopedLock lock(clientsLock);
  lastSeenByIp[ip] = now;
  pruneStaleClients(now);
}

void RemoteHttpServer::pruneStaleClients(juce::int64 nowMs)
{
  for (auto it = lastSeenByIp.begin(); it != lastSeenByIp.end();)
  {
    if (nowMs - it->second > kActiveClientWindowMs * 4)
      it = lastSeenByIp.erase(it);
    else
      ++it;
  }
}

int RemoteHttpServer::activeClientCount() const
{
  const auto now = (juce::int64) juce::Time::getMillisecondCounter();
  const juce::ScopedLock lock(clientsLock);
  int count = 0;
  for (const auto& entry : lastSeenByIp)
  {
    if (blockedIps.count(entry.first) != 0)
      continue;
    if (now - entry.second <= kActiveClientWindowMs)
      ++count;
  }
  return count;
}

std::vector<RemoteClientInfo> RemoteHttpServer::listClients() const
{
  const auto now = (juce::int64) juce::Time::getMillisecondCounter();
  const juce::ScopedLock lock(clientsLock);
  std::vector<RemoteClientInfo> out;

  juce::StringArray ips;
  for (const auto& entry : lastSeenByIp)
    ips.addIfNotAlreadyThere(entry.first);
  for (const auto& ip : blockedIps)
    ips.addIfNotAlreadyThere(ip);
  ips.sort(false);

  for (const auto& ip : ips)
  {
    RemoteClientInfo info;
    info.ip = ip;
    info.blocked = blockedIps.count(ip) != 0;
    const auto it = lastSeenByIp.find(ip);
    if (it != lastSeenByIp.end())
    {
      info.lastSeenMs = it->second;
      info.active = (! info.blocked) && (now - it->second <= kActiveClientWindowMs);
    }
    out.push_back(info);
  }
  return out;
}

void RemoteHttpServer::blockClient(const juce::String& ip)
{
  const auto cleaned = ip.trim();
  if (cleaned.isEmpty())
    return;
  const juce::ScopedLock lock(clientsLock);
  blockedIps.insert(cleaned);
}

void RemoteHttpServer::unblockClient(const juce::String& ip)
{
  const juce::ScopedLock lock(clientsLock);
  blockedIps.erase(ip.trim());
}

bool RemoteHttpServer::isClientBlocked(const juce::String& ip) const
{
  const juce::ScopedLock lock(clientsLock);
  return blockedIps.count(ip.trim()) != 0;
}

juce::StringArray RemoteHttpServer::blockedClients() const
{
  const juce::ScopedLock lock(clientsLock);
  juce::StringArray out;
  for (const auto& ip : blockedIps)
    out.add(ip);
  out.sort(false);
  return out;
}

bool RemoteHttpServer::parseRequest(const juce::String& raw, HttpRequest& out)
{
  const auto headerEnd = raw.indexOf("\r\n\r\n");
  if (headerEnd < 0)
    return false;

  const auto headerBlock = raw.substring(0, headerEnd);
  auto lines = juce::StringArray::fromLines(headerBlock.replace("\r", ""));
  if (lines.isEmpty())
    return false;

  auto parts = juce::StringArray::fromTokens(lines[0], " ", "");
  if (parts.size() < 2)
    return false;

  out.method = parts[0].toUpperCase();
  auto target = parts[1];
  const auto q = target.indexOfChar('?');
  if (q >= 0)
  {
    out.path = target.substring(0, q);
    out.query = target.substring(q + 1);
  }
  else
  {
    out.path = target;
    out.query = {};
  }

  for (int i = 1; i < lines.size(); ++i)
  {
    if (lines[i].startsWithIgnoreCase("Content-Type:"))
      out.contentType = lines[i].fromFirstOccurrenceOf(":", false, false).trim();
    else if (lines[i].startsWithIgnoreCase("Authorization:"))
      out.authorization = lines[i].fromFirstOccurrenceOf(":", false, false).trim();
    else if (lines[i].startsWithIgnoreCase("Cookie:"))
      out.cookie = lines[i].fromFirstOccurrenceOf(":", false, false).trim();
    else if (lines[i].startsWithIgnoreCase("Host:"))
      out.host = lines[i].fromFirstOccurrenceOf(":", false, false).trim();
    else if (lines[i].startsWithIgnoreCase("Origin:"))
      out.origin = lines[i].fromFirstOccurrenceOf(":", false, false).trim();
  }

  const int declared = contentLengthOf(headerBlock);
  const auto bodyStart = headerEnd + 4;
  out.body = raw.substring(bodyStart);
  juce::ignoreUnused(declared);
  return out.method.isNotEmpty() && out.path.isNotEmpty();
}

void RemoteHttpServer::writeResponse(juce::StreamingSocket& client, const HttpResponse& response)
{
  const auto bodyUtf8 = response.body.toRawUTF8();
  const int bodyBytes = (int) std::strlen(bodyUtf8);
  juce::String header;
  header << "HTTP/1.1 " << response.statusCode << " "
         << (response.statusCode == 200 ? "OK"
             : response.statusCode == 204 ? "No Content"
             : response.statusCode == 400 ? "Bad Request"
             : response.statusCode == 403 ? "Forbidden"
             : response.statusCode == 404 ? "Not Found"
             : response.statusCode == 405 ? "Method Not Allowed"
             : response.statusCode == 413 ? "Payload Too Large"
             : "Error")
         << "\r\n"
         << "Content-Type: " << response.contentType << "\r\n"
         << "Content-Length: " << bodyBytes << "\r\n"
         << "Connection: close\r\n"
         << "Cache-Control: no-store\r\n"
         << "Referrer-Policy: no-referrer\r\n"
         << "X-Content-Type-Options: nosniff\r\n"
         << "\r\n";

  const auto headerUtf8 = header.toRawUTF8();
  client.write(headerUtf8, (int) std::strlen(headerUtf8));
  if (bodyBytes > 0)
    client.write(bodyUtf8, bodyBytes);
}

void RemoteHttpServer::handleClient(std::unique_ptr<juce::StreamingSocket> client)
{
  if (client == nullptr)
    return;

  openConnections.fetch_add(1, std::memory_order_acq_rel);
  struct ConnectionGuard
  {
    std::atomic<int>& counter;
    ~ConnectionGuard() { counter.fetch_sub(1, std::memory_order_acq_rel); }
  } guard { openConnections };

  const auto peerIp = client->getHostName().trim();
  if (isClientBlocked(peerIp))
  {
    DeniedPageFactory localDenied;
    {
      const juce::ScopedLock lock(handlerLock);
      localDenied = deniedPageFactory;
    }
    HttpResponse denied;
    if (localDenied)
      denied = localDenied();
    else
    {
      denied.statusCode = 404;
      denied.contentType = "text/plain; charset=utf-8";
      denied.body = cuedeck::u8s(u8"Não encontrado.");
    }
    writeResponse(*client, denied);
    return;
  }

  auto raw = readUntilHeaders(*client);
  if (raw.isEmpty())
    return;

  const auto headerEnd = raw.indexOf("\r\n\r\n");
  if (headerEnd >= 0)
  {
    const int need = contentLengthOf(raw.substring(0, headerEnd));
    int have = raw.length() - (headerEnd + 4);
    char chunk[1024];
    const auto deadline = juce::Time::getMillisecondCounter() + (juce::uint32) kReadTimeoutMs;
    while (need > 0 && have < need)
    {
      const auto remaining = (int) deadline - (int) juce::Time::getMillisecondCounter();
      if (remaining <= 0)
        break;
      if (client->waitUntilReady(true, juce::jmin(remaining, 250)) <= 0)
        break;
      const int n = client->read(chunk, (int) sizeof(chunk), false);
      if (n <= 0)
        break;
      raw += juce::String::fromUTF8(chunk, n);
      have += n;
    }
  }

  HttpRequest request;
  request.clientIp = peerIp;
  HttpResponse response;
  if (! parseRequest(raw, request))
  {
    response.statusCode = 400;
    response.body = cuedeck::u8s(u8"Pedido HTTP inválido.");
    writeResponse(*client, response);
    return;
  }

  // Revalidar bloqueio antes de despachar (pode ter sido bloqueado a meio).
  if (isClientBlocked(peerIp))
  {
    DeniedPageFactory localDenied;
    {
      const juce::ScopedLock lock(handlerLock);
      localDenied = deniedPageFactory;
    }
    if (localDenied)
      response = localDenied();
    else
    {
      response.statusCode = 404;
      response.body = cuedeck::u8s(u8"Não encontrado.");
    }
    writeResponse(*client, response);
    return;
  }

  RequestHandler localHandler;
  {
    const juce::ScopedLock lock(handlerLock);
    localHandler = handler;
  }

  if (localHandler)
    response = localHandler(request);
  else
  {
    response.statusCode = 503;
    response.body = "Handler em falta.";
  }

  // Só conta como cliente activo quem acertou o token (não 404).
  if (response.statusCode != 404 && peerIp.isNotEmpty())
    noteClientSeen(peerIp);

  writeResponse(*client, response);
}
}

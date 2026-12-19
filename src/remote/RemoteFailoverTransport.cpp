#include "remote/RemoteFailoverTransport.h"
#include "app/Utf8.h"

namespace cuedeck::remote
{
RemoteFailoverTransport::RemoteFailoverTransport()
  : juce::Thread("FailoverTCP")
{
  session_.setSessionId(juce::Uuid().toDashedString());
}

RemoteFailoverTransport::~RemoteFailoverTransport()
{
  stop();
}

void RemoteFailoverTransport::setRole(FailoverRole role)
{
  role_.store(role);
}

void RemoteFailoverTransport::setSessionId(const juce::String& id)
{
  session_.setSessionId(id);
}

juce::String RemoteFailoverTransport::sessionId() const
{
  return session_.getSessionId();
}

bool RemoteFailoverTransport::start()
{
  stop();
  const auto r = role_.load();
  if (r == FailoverRole::Off)
    return false;

  if (r == FailoverRole::Principal)
  {
    server_ = std::make_unique<juce::StreamingSocket>();
    if (! server_->createListener(listenPort_))
    {
      server_.reset();
      return false;
    }
  }

  startThread(juce::Thread::Priority::background);
  startTimerHz(2);
  return true;
}

void RemoteFailoverTransport::stop()
{
  stopTimer();
  signalThreadShouldExit();
  {
    const juce::ScopedLock sl(ioLock_);
    if (socket_ != nullptr)
      socket_->close();
    if (server_ != nullptr)
      server_->close();
  }
  stopThread(2000);
  {
    const juce::ScopedLock sl(ioLock_);
    socket_.reset();
    server_.reset();
  }
  connected_.store(false);
  if (onConnectionChanged)
    onConnectionChanged();
}

std::int64_t RemoteFailoverTransport::msSinceLastHeartbeat() const noexcept
{
  const auto last = lastHeartbeatMs_.load();
  if (last <= 0)
    return -1;
  return juce::Time::currentTimeMillis() - last;
}

void RemoteFailoverTransport::timerCallback()
{
  if (role_.load() != FailoverRole::Principal || ! connected_.load())
    return;
  auto hb = session_.makeHeartbeat();
  auto* o = new juce::DynamicObject();
  o->setProperty("projectHash", projectHash_);
  hb.payload = juce::var(o);
  sendEnvelope(hb);
}

void RemoteFailoverTransport::publishStateSnapshot(const juce::var& state)
{
  if (role_.load() != FailoverRole::Principal || ! connected_.load())
    return;
  sendEnvelope(session_.makeStateSnapshot(state));
}

void RemoteFailoverTransport::mirrorCommand(const juce::String& command, const juce::var& args)
{
  if (role_.load() != FailoverRole::Principal || ! connected_.load())
    return;
  sendEnvelope(session_.makeCommandMirror(command, args));
}

void RemoteFailoverTransport::requestTakeover()
{
  sendEnvelope(session_.makeTakeoverRequest());
}

bool RemoteFailoverTransport::sendEnvelope(const FailoverEventEnvelope& env)
{
  const auto json = juce::JSON::toString(env.toVar(), false) + "\n";
  const juce::ScopedLock sl(ioLock_);
  if (socket_ == nullptr || ! socket_->isConnected())
    return false;
  const int n = socket_->write(json.toRawUTF8(), json.getNumBytesAsUTF8());
  return n > 0;
}

void RemoteFailoverTransport::markHeartbeat()
{
  lastHeartbeatMs_.store(juce::Time::currentTimeMillis());
}

void RemoteFailoverTransport::handleLine(const juce::String& line)
{
  auto parsed = juce::JSON::parse(line);
  FailoverEventEnvelope env;
  juce::String error;
  if (! FailoverEventEnvelope::fromVar(parsed, env, error))
    return;

  if (env.sequence != 0)
  {
    if (env.sequence <= lastSeenSequence_ && ! takeoverActive_)
      return; // duplicado / antigo
    lastSeenSequence_ = juce::jmax(lastSeenSequence_, env.sequence);
  }

  if (env.type == FailoverEventType::Heartbeat)
  {
    markHeartbeat();
    if (env.payload.isObject())
      peerProjectHash_ = env.payload.getProperty("projectHash", {}).toString();
    return;
  }
  if (env.type == FailoverEventType::StateSnapshot)
  {
    markHeartbeat();
    return;
  }
  if (env.type == FailoverEventType::CommandMirror)
  {
    if (role_.load() != FailoverRole::Reserva || takeoverActive_)
      return;
    const auto cmd = env.payload.getProperty("command", {}).toString();
    const auto args = env.payload.getProperty("args", {});
    if (onMirroredCommand && cmd.isNotEmpty())
      juce::MessageManager::callAsync([this, cmd, args]
      {
        if (onMirroredCommand)
          onMirroredCommand(cmd, args);
      });
    return;
  }
  if (env.type == FailoverEventType::TakeoverRequest)
  {
    takeoverActive_ = true;
    if (onTakeoverRequested)
      juce::MessageManager::callAsync([this]
      {
        if (onTakeoverRequested)
          onTakeoverRequested();
      });
  }
}

void RemoteFailoverTransport::run()
{
  while (! threadShouldExit())
  {
    if (role_.load() == FailoverRole::Principal && server_ != nullptr)
    {
      if (socket_ == nullptr || ! socket_->isConnected())
      {
        auto* accepted = server_->waitForNextConnection();
        if (accepted != nullptr)
        {
          const juce::ScopedLock sl(ioLock_);
          socket_.reset(accepted);
          connected_.store(true);
          markHeartbeat();
          if (onConnectionChanged)
            juce::MessageManager::callAsync([this]
            {
              if (onConnectionChanged)
                onConnectionChanged();
            });
        }
      }
    }
    else if (role_.load() == FailoverRole::Reserva)
    {
      if (socket_ == nullptr || ! socket_->isConnected())
      {
        auto sock = std::make_unique<juce::StreamingSocket>();
        if (sock->connect(peerHost_, listenPort_, 800))
        {
          const juce::ScopedLock sl(ioLock_);
          socket_ = std::move(sock);
          connected_.store(true);
          markHeartbeat();
          if (onConnectionChanged)
            juce::MessageManager::callAsync([this]
            {
              if (onConnectionChanged)
                onConnectionChanged();
            });
        }
        else
        {
          wait(500);
          continue;
        }
      }
    }

    char buf[1024];
    int n = 0;
    {
      const juce::ScopedLock sl(ioLock_);
      if (socket_ != nullptr && socket_->isConnected())
        n = socket_->read(buf, (int) sizeof(buf), false);
    }
    if (n < 0)
    {
      connected_.store(false);
      {
        const juce::ScopedLock sl(ioLock_);
        socket_.reset();
      }
      if (onConnectionChanged)
        juce::MessageManager::callAsync([this]
        {
          if (onConnectionChanged)
            onConnectionChanged();
        });
      wait(200);
      continue;
    }
    if (n == 0)
    {
      wait(20);
      continue;
    }
    readAccum_ += juce::String::fromUTF8(buf, n);
    while (true)
    {
      const int nl = readAccum_.indexOfChar('\n');
      if (nl < 0)
        break;
      const auto line = readAccum_.substring(0, nl).trim();
      readAccum_ = readAccum_.substring(nl + 1);
      if (line.isNotEmpty())
        handleLine(line);
    }
  }
}

juce::String RemoteFailoverTransport::statusText() const
{
  const auto r = role_.load();
  if (r == FailoverRole::Off)
    return cuedeck::u8s(u8"Reserva 2.º PC: desligado");
  juce::String role = r == FailoverRole::Principal ? cuedeck::u8s(u8"Principal")
                                                   : cuedeck::u8s(u8"Reserva");
  juce::String link = connected_.load() ? cuedeck::u8s(u8"ligado")
                                        : cuedeck::u8s(u8"à espera");
  const auto ms = msSinceLastHeartbeat();
  juce::String hb = ms < 0 ? cuedeck::u8s(u8"—") : (juce::String((int) ms) + " ms");
  juce::String diverge;
  if (peerProjectHash_.isNotEmpty() && projectHash_.isNotEmpty()
      && peerProjectHash_ != projectHash_)
    diverge = cuedeck::u8s(u8" · hash divergente");
  return cuedeck::u8s(u8"Reserva 2.º PC: ") + role + " · " + link
         + cuedeck::u8s(u8" · último HB ") + hb + diverge;
}
}

#include "remote/RemoteFailoverSession.h"
#include "app/Utf8.h"

namespace cuedeck::remote
{
juce::String FailoverEventEnvelope::typeToString(FailoverEventType t)
{
  switch (t)
  {
    case FailoverEventType::Heartbeat: return "heartbeat";
    case FailoverEventType::StateSnapshot: return "stateSnapshot";
    case FailoverEventType::CommandMirror: return "commandMirror";
    case FailoverEventType::TakeoverRequest: return "takeoverRequest";
    case FailoverEventType::TakeoverAck: return "takeoverAck";
  }
  return "heartbeat";
}

bool FailoverEventEnvelope::typeFromString(const juce::String& s, FailoverEventType& out)
{
  const auto k = s.trim();
  if (k == "heartbeat") { out = FailoverEventType::Heartbeat; return true; }
  if (k == "stateSnapshot") { out = FailoverEventType::StateSnapshot; return true; }
  if (k == "commandMirror") { out = FailoverEventType::CommandMirror; return true; }
  if (k == "takeoverRequest") { out = FailoverEventType::TakeoverRequest; return true; }
  if (k == "takeoverAck") { out = FailoverEventType::TakeoverAck; return true; }
  return false;
}

juce::var FailoverEventEnvelope::toVar() const
{
  auto* o = new juce::DynamicObject();
  o->setProperty("type", typeToString(type));
  o->setProperty("sessionId", sessionId);
  o->setProperty("sequence", (juce::int64) sequence);
  o->setProperty("unixMs", (juce::int64) unixMs);
  o->setProperty("payload", payload);
  return juce::var(o);
}

bool FailoverEventEnvelope::fromVar(const juce::var& v, FailoverEventEnvelope& out, juce::String& error)
{
  auto* o = v.getDynamicObject();
  if (o == nullptr)
  {
    error = cuedeck::u8s(u8"Envelope inválido.");
    return false;
  }
  FailoverEventType t;
  if (! typeFromString(o->getProperty("type").toString(), t))
  {
    error = cuedeck::u8s(u8"Tipo de evento desconhecido.");
    return false;
  }
  out.type = t;
  out.sessionId = o->getProperty("sessionId").toString();
  out.sequence = (std::uint64_t) (juce::int64) o->getProperty("sequence");
  out.unixMs = (std::int64_t) o->getProperty("unixMs");
  out.payload = o->getProperty("payload");
  return true;
}

FailoverEventEnvelope RemoteFailoverSession::makeHeartbeat() const
{
  FailoverEventEnvelope e;
  e.type = FailoverEventType::Heartbeat;
  e.sessionId = sessionId;
  e.sequence = nextSeq++;
  e.unixMs = juce::Time::currentTimeMillis();
  return e;
}

FailoverEventEnvelope RemoteFailoverSession::makeStateSnapshot(const juce::var& state) const
{
  FailoverEventEnvelope e;
  e.type = FailoverEventType::StateSnapshot;
  e.sessionId = sessionId;
  e.sequence = nextSeq++;
  e.unixMs = juce::Time::currentTimeMillis();
  e.payload = state;
  return e;
}

FailoverEventEnvelope RemoteFailoverSession::makeCommandMirror(const juce::String& command,
                                                              const juce::var& args) const
{
  FailoverEventEnvelope e;
  e.type = FailoverEventType::CommandMirror;
  e.sessionId = sessionId;
  e.sequence = nextSeq++;
  e.unixMs = juce::Time::currentTimeMillis();
  auto* o = new juce::DynamicObject();
  o->setProperty("command", command);
  o->setProperty("args", args);
  e.payload = juce::var(o);
  return e;
}

FailoverEventEnvelope RemoteFailoverSession::makeTakeoverRequest() const
{
  FailoverEventEnvelope e;
  e.type = FailoverEventType::TakeoverRequest;
  e.sessionId = sessionId;
  e.sequence = nextSeq++;
  e.unixMs = juce::Time::currentTimeMillis();
  return e;
}
}

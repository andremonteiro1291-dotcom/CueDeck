#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

#include <cstdint>

namespace cuedeck::remote
{
/**
 * Stub API — reserva 2.º PC (em desenvolvimento).
 * Envelope de eventos para sincronização futura; sem rede nesta fase.
 */
enum class FailoverEventType
{
  Heartbeat,
  StateSnapshot,
  CommandMirror,
  TakeoverRequest,
  TakeoverAck
};

struct FailoverEventEnvelope
{
  FailoverEventType type = FailoverEventType::Heartbeat;
  juce::String sessionId;
  std::uint64_t sequence = 0;
  std::int64_t unixMs = 0;
  juce::var payload;

  static juce::String typeToString(FailoverEventType t);
  static bool typeFromString(const juce::String& s, FailoverEventType& out);

  juce::var toVar() const;
  static bool fromVar(const juce::var& v, FailoverEventEnvelope& out, juce::String& error);
};

/** Sessão remota de failover — apenas esboço de API. */
class RemoteFailoverSession
{
public:
  void setSessionId(const juce::String& id) { sessionId = id; }
  juce::String getSessionId() const { return sessionId; }

  FailoverEventEnvelope makeHeartbeat() const;
  FailoverEventEnvelope makeStateSnapshot(const juce::var& state) const;
  FailoverEventEnvelope makeCommandMirror(const juce::String& command, const juce::var& args) const;
  FailoverEventEnvelope makeTakeoverRequest() const;

private:
  juce::String sessionId;
  mutable std::uint64_t nextSeq = 1;
};
}

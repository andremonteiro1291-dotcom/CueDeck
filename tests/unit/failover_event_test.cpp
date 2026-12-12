#include "remote/RemoteFailoverSession.h"

#include <iostream>

int main()
{
  using namespace cuedeck::remote;

  RemoteFailoverSession session;
  session.setSessionId("sess-test");
  auto hb = session.makeHeartbeat();
  const auto v = hb.toVar();

  FailoverEventEnvelope round;
  juce::String error;
  if (! FailoverEventEnvelope::fromVar(v, round, error))
  {
    std::cerr << "fromVar failed: " << error << "\n";
    return 1;
  }
  if (round.type != FailoverEventType::Heartbeat
      || round.sessionId != "sess-test"
      || round.sequence != 1)
  {
    std::cerr << "roundtrip mismatch\n";
    return 1;
  }

  auto snap = session.makeStateSnapshot(juce::var("ok"));
  if (snap.sequence != 2 || snap.type != FailoverEventType::StateSnapshot)
  {
    std::cerr << "snapshot seq/type\n";
    return 1;
  }

  auto cmd = session.makeCommandMirror("go", {});
  if (cmd.sequence != 3 || cmd.type != FailoverEventType::CommandMirror)
  {
    std::cerr << "command_mirror\n";
    return 1;
  }
  // Duplicado: mesma sequence deve ser ignorável pelo receptor (teste de contrato).
  if (cmd.sequence <= snap.sequence)
  {
    std::cerr << "sequence_not_monotonic\n";
    return 1;
  }

  return 0;
}

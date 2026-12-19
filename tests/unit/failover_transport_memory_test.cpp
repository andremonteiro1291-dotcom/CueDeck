#include "failover/InMemoryFailoverTransport.h"
#include "failover/ProjectRevisionJournal.h"

#include <atomic>
#include <iostream>

namespace
{
int fail(const char* msg)
{
  std::cerr << "failover_transport_memory_test: " << msg << "\n";
  return 1;
}
}

int main()
{
  using namespace cuedeck::failover;

  // Transporte em memória com framing partido
  {
    InMemoryFailoverTransport a, b;
    InMemoryFailoverTransport::pair(a, b);

    std::atomic<int> received { 0 };
    juce::String last;
    b.onMessage = [&](const FailoverWireMessage& msg)
    {
      last = juce::String::fromUTF8((const char*) msg.payloadUtf8.getData(),
                                    (int) msg.payloadUtf8.getSize());
      received.fetch_add(1);
    };

    if (! a.start() || ! b.start())
      return fail("start pair");

    juce::MemoryBlock payload;
    const juce::String json { R"({"cmd":"go","cueId":"c014","nested":{"g":1}})" };
    payload.append(json.toRawUTF8(), (size_t) json.getNumBytesAsUTF8());

    juce::String error;
    if (! a.sendPayload(payload, error))
      return fail("send");
    if (received.load() != 1 || last != json)
      return fail("receive mismatch");

    // Encerramento enquanto há bytes pendentes no decoder (simulação)
    {
      juce::MemoryBlock frame;
      if (! FailoverFrameCodec::encodeUtf8String(R"({"x":1})", frame, error))
        return fail("encode pending");
      // Só o header — frame incompleto
      if (! b.injectRawBytes(frame.getData(), 2, error))
        return fail("inject partial header");
      if (b.pendingDecodeBytes() < 2)
        return fail("pending expected");
      b.stop();
      if (b.pendingDecodeBytes() != 0)
        return fail("stop should reset decoder");
    }
  }

  // Diário: alteração ainda não guardada + deltas R+1
  {
    ProjectRevisionJournal journal;
    journal.markConsistencyPoint();
    if (journal.consistencyRevision() != 0)
      return fail("empty consistency");

    const auto r1 = journal.append("cue.rename", "c1", juce::var("Entrada"));
    const auto r2 = journal.append("cue.reorder", {}, juce::var(2));
    if (r1 != 1 || r2 != 2 || journal.currentRevision() != 2)
      return fail("revisions");

    journal.markConsistencyPoint();
    if (journal.consistencyRevision() != 2)
      return fail("consistency after mutations");

    const auto pending = journal.deltasAfter(0);
    if (pending.size() != 2)
      return fail("deltas from 0");
    const auto after1 = journal.deltasAfter(1);
    if (after1.size() != 1 || after1[0].revision != 2)
      return fail("deltas after 1");
  }

  return 0;
}

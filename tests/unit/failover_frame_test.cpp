#include "app/Utf8.h"
#include "failover/FailoverFrameCodec.h"

#include <iostream>
#include <vector>

namespace
{
int fail(const char* msg)
{
  std::cerr << "failover_frame_test: " << msg << "\n";
  return 1;
}
}

int main()
{
  using namespace cuedeck::failover;

  // Roundtrip JSON aninhado
  {
    const auto json = juce::String(R"({"type":"state","nested":{"cue":"014","meta":[1,2,3]}})");
    juce::MemoryBlock frame;
    juce::String error;
    if (! FailoverFrameCodec::encodeUtf8String(json, frame, error))
      return fail("encode nested");

    FailoverFrameCodec dec;
    std::vector<juce::MemoryBlock> out;
    if (! dec.feed(frame.getData(), (int) frame.getSize(), out, error) || out.size() != 1)
      return fail("decode nested");

    const auto got = juce::String::fromUTF8((const char*) out[0].getData(), (int) out[0].getSize());
    if (got != json)
      return fail("nested payload mismatch");
  }

  // UTF-8 multi-byte partido a meio do frame (acentos pt-PT)
  {
    const auto json = juce::String(R"({"name":")")
                      + cuedeck::u8s(u8"Entrada da rainha — música")
                      + juce::String(R"("})");
    juce::MemoryBlock frame;
    juce::String error;
    if (! FailoverFrameCodec::encodeUtf8String(json, frame, error))
      return fail("encode utf8");

    FailoverFrameCodec dec;
    std::vector<juce::MemoryBlock> out;
    const auto* bytes = static_cast<const char*>(frame.getData());
    const int n = (int) frame.getSize();

    // Cortar no meio do payload (depois do header) para forçar continuação UTF-8.
    const int cut = juce::jlimit(5, n - 2, n / 2);
    if (! dec.feed(bytes, cut, out, error))
      return fail("partial feed 1");
    if (! out.empty())
      return fail("should not complete on partial");
    if (! dec.feed(bytes + cut, n - cut, out, error) || out.size() != 1)
      return fail("partial feed 2");

    const auto got = juce::String::fromUTF8((const char*) out[0].getData(), (int) out[0].getSize());
    if (got != json)
      return fail("utf8 split mismatch");
  }

  // Vários frames numa única leitura
  {
    juce::MemoryBlock f1, f2, combined;
    juce::String error;
    if (! FailoverFrameCodec::encodeUtf8String(R"({"a":1})", f1, error))
      return fail("encode a");
    if (! FailoverFrameCodec::encodeUtf8String(R"({"b":2})", f2, error))
      return fail("encode b");
    combined.append(f1.getData(), f1.getSize());
    combined.append(f2.getData(), f2.getSize());

    FailoverFrameCodec dec;
    std::vector<juce::MemoryBlock> out;
    if (! dec.feed(combined.getData(), (int) combined.getSize(), out, error) || out.size() != 2)
      return fail("multi-frame");
  }

  // Rejeitar comprimento acima do máximo antes de alocar payload
  {
    std::uint8_t hdr[4];
    writeUint32BE(hdr, kMaxFramePayloadBytes + 1);
    FailoverFrameCodec dec;
    std::vector<juce::MemoryBlock> out;
    juce::String error;
    if (dec.feed(hdr, 4, out, error))
      return fail("should reject oversized length");
  }

  return 0;
}

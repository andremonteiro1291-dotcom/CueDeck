#include "failover/FailoverFrameCodec.h"
#include "app/Utf8.h"

#include <cstring>

namespace cuedeck::failover
{
bool FailoverFrameCodec::encode(const juce::MemoryBlock& payloadUtf8, juce::MemoryBlock& outFrame,
                                juce::String& error)
{
  const auto n = (std::uint32_t) payloadUtf8.getSize();
  if (n == 0)
  {
    error = cuedeck::u8s(u8"Frame vazio.");
    return false;
  }
  if (n > kMaxFramePayloadBytes)
  {
    error = cuedeck::u8s(u8"Frame excede o máximo de 256 KiB.");
    return false;
  }

  outFrame.setSize((size_t) n + 4u, false);
  auto* dst = static_cast<std::uint8_t*>(outFrame.getData());
  writeUint32BE(dst, n);
  std::memcpy(dst + 4, payloadUtf8.getData(), (size_t) n);
  error.clear();
  return true;
}

bool FailoverFrameCodec::encodeUtf8String(const juce::String& utf8Text, juce::MemoryBlock& outFrame,
                                          juce::String& error)
{
  const auto raw = utf8Text.toRawUTF8();
  const auto nbytes = utf8Text.getNumBytesAsUTF8();
  juce::MemoryBlock payload((const void*) raw, (size_t) nbytes);
  return encode(payload, outFrame, error);
}

void FailoverFrameCodec::reset()
{
  accumulator.reset();
  lengthKnown = false;
  expectedPayload = 0;
}

bool FailoverFrameCodec::feed(const void* data, int numBytes,
                              std::vector<juce::MemoryBlock>& outPayloads, juce::String& error)
{
  outPayloads.clear();
  error.clear();

  if (data == nullptr || numBytes <= 0)
    return true;

  accumulator.append(data, (size_t) numBytes);

  while (true)
  {
    const auto size = accumulator.getSize();
    auto* bytes = static_cast<const std::uint8_t*>(accumulator.getData());

    if (! lengthKnown)
    {
      if (size < 4)
        return true;

      expectedPayload = readUint32BE(bytes);
      if (expectedPayload == 0)
      {
        error = cuedeck::u8s(u8"Comprimento de frame inválido (0).");
        reset();
        return false;
      }
      if (expectedPayload > kMaxFramePayloadBytes)
      {
        error = cuedeck::u8s(u8"Comprimento de frame acima do máximo permitido.");
        reset();
        return false;
      }
      lengthKnown = true;
    }

    const auto need = (size_t) expectedPayload + 4u;
    if (size < need)
      return true;

    juce::MemoryBlock payload(bytes + 4, (size_t) expectedPayload);
    outPayloads.push_back(std::move(payload));

    // Remover o frame consumido; manter o resto para o próximo.
    juce::MemoryBlock rest;
    if (size > need)
      rest.append(bytes + need, size - need);
    accumulator = std::move(rest);
    lengthKnown = false;
    expectedPayload = 0;
  }
}
}

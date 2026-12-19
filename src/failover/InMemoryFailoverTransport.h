#pragma once

#include "failover/FailoverFrameCodec.h"
#include "failover/IFailoverTransport.h"

#include <memory>

namespace cuedeck::failover
{
/**
 * Par de transportes em memória para CTest sem sockets.
 * Ligar A e B com pair(); cada send entrega frames completos ao peer.
 */
class InMemoryFailoverTransport final : public IFailoverTransport
{
public:
  InMemoryFailoverTransport();
  ~InMemoryFailoverTransport() override;

  static void pair(InMemoryFailoverTransport& a, InMemoryFailoverTransport& b);

  bool start() override;
  void stop() override;
  bool isConnected() const noexcept override;

  bool sendPayload(const juce::MemoryBlock& payloadUtf8, juce::String& error) override;

  /** Entrega bytes crus ao codec local (simula leituras parciais / vários frames). */
  bool injectRawBytes(const void* data, int numBytes, juce::String& error);

  int pendingDecodeBytes() const noexcept { return decoder.pendingBytes(); }

private:
  void deliverToPeer(const juce::MemoryBlock& framed);

  FailoverFrameCodec decoder;
  InMemoryFailoverTransport* peer_ = nullptr;
  bool started_ = false;
  bool connected_ = false;
  std::uint64_t nextSequence_ = 1;
};
}

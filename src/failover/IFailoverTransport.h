#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <functional>
#include <memory>

namespace cuedeck::failover
{
/** Mensagem de aplicação já descodificada (payload JSON UTF-8). */
struct FailoverWireMessage
{
  juce::MemoryBlock payloadUtf8;
  std::uint64_t sequence = 0;
};

/**
 * Transporte injectável (P0): memória, TCP, TLS.
 * A UI e o motor nunca falam com sockets directamente.
 */
class IFailoverTransport
{
public:
  virtual ~IFailoverTransport() = default;

  virtual bool start() = 0;
  virtual void stop() = 0;
  virtual bool isConnected() const noexcept = 0;

  /** Envia um payload JSON UTF-8 (o codec aplica framing). Escrita parcial = falha. */
  virtual bool sendPayload(const juce::MemoryBlock& payloadUtf8, juce::String& error) = 0;

  std::function<void(const FailoverWireMessage&)> onMessage;
  std::function<void()> onConnectionChanged;
};

using FailoverTransportPtr = std::unique_ptr<IFailoverTransport>;
}

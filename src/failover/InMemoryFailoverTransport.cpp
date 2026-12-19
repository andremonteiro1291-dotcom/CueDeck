#include "failover/InMemoryFailoverTransport.h"
#include "app/Utf8.h"

namespace cuedeck::failover
{
InMemoryFailoverTransport::InMemoryFailoverTransport() = default;

InMemoryFailoverTransport::~InMemoryFailoverTransport()
{
  stop();
}

void InMemoryFailoverTransport::pair(InMemoryFailoverTransport& a, InMemoryFailoverTransport& b)
{
  a.peer_ = &b;
  b.peer_ = &a;
}

bool InMemoryFailoverTransport::start()
{
  started_ = true;
  connected_ = peer_ != nullptr;
  if (onConnectionChanged)
    onConnectionChanged();
  return connected_;
}

void InMemoryFailoverTransport::stop()
{
  started_ = false;
  connected_ = false;
  decoder.reset();
  if (onConnectionChanged)
    onConnectionChanged();
}

bool InMemoryFailoverTransport::isConnected() const noexcept
{
  return started_ && connected_ && peer_ != nullptr;
}

void InMemoryFailoverTransport::deliverToPeer(const juce::MemoryBlock& framed)
{
  if (peer_ == nullptr || ! peer_->started_)
    return;

  juce::String error;
  // Simular leitura possivelmente fragmentada: metade + resto.
  const auto n = (int) framed.getSize();
  if (n <= 1)
  {
    peer_->injectRawBytes(framed.getData(), n, error);
    return;
  }

  const int mid = n / 2;
  if (! peer_->injectRawBytes(framed.getData(), mid, error))
    return;
  peer_->injectRawBytes(static_cast<const char*>(framed.getData()) + mid, n - mid, error);
}

bool InMemoryFailoverTransport::sendPayload(const juce::MemoryBlock& payloadUtf8, juce::String& error)
{
  if (! isConnected())
  {
    error = cuedeck::u8s(u8"Transporte em memória não ligado.");
    return false;
  }

  juce::MemoryBlock frame;
  if (! FailoverFrameCodec::encode(payloadUtf8, frame, error))
    return false;

  // Contrato P0: envio atómico do frame completo (sem aceitar escrita parcial como sucesso).
  deliverToPeer(frame);
  error.clear();
  return true;
}

bool InMemoryFailoverTransport::injectRawBytes(const void* data, int numBytes, juce::String& error)
{
  std::vector<juce::MemoryBlock> payloads;
  if (! decoder.feed(data, numBytes, payloads, error))
    return false;

  for (auto& p : payloads)
  {
    FailoverWireMessage msg;
    msg.payloadUtf8 = std::move(p);
    msg.sequence = nextSequence_++;
    if (onMessage)
      onMessage(msg);
  }
  return true;
}
}

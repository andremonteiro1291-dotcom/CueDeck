#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <vector>

namespace cuedeck::failover
{
/** Limite inicial por frame (plano Failover P0/P1). Manifestos maiores serão paginados. */
inline constexpr std::uint32_t kMaxFramePayloadBytes = 256u * 1024u;

/**
 * Framing pós-TLS: uint32 big-endian (comprimento do payload) + JSON UTF-8 compacto.
 * Não faz I/O; só empacota/desempacota buffers — seguro para testes e workers de rede.
 */
class FailoverFrameCodec
{
public:
  /** Empacota payload UTF-8. Devolve false se vazio ou acima do máximo. */
  static bool encode(const juce::MemoryBlock& payloadUtf8, juce::MemoryBlock& outFrame,
                     juce::String& error);

  static bool encodeUtf8String(const juce::String& utf8Text, juce::MemoryBlock& outFrame,
                               juce::String& error);

  /**
   * Alimenta bytes lidos (possivelmente parciais / vários frames).
   * Extrai frames completos para `outPayloads` (só o JSON, sem o prefixo de comprimento).
   * Rejeita frames com comprimento > kMaxFramePayloadBytes antes de reservar memória.
   */
  bool feed(const void* data, int numBytes, std::vector<juce::MemoryBlock>& outPayloads,
            juce::String& error);

  /** Bytes ainda em espera de um frame incompleto. */
  int pendingBytes() const noexcept { return (int) accumulator.getSize(); }

  void reset();

private:
  juce::MemoryBlock accumulator;
  bool lengthKnown = false;
  std::uint32_t expectedPayload = 0;
};

/** Converte 4 bytes big-endian em uint32. */
inline std::uint32_t readUint32BE(const std::uint8_t* p) noexcept
{
  return (std::uint32_t(p[0]) << 24) | (std::uint32_t(p[1]) << 16)
         | (std::uint32_t(p[2]) << 8) | std::uint32_t(p[3]);
}

inline void writeUint32BE(std::uint8_t* p, std::uint32_t v) noexcept
{
  p[0] = (std::uint8_t) ((v >> 24) & 0xff);
  p[1] = (std::uint8_t) ((v >> 16) & 0xff);
  p[2] = (std::uint8_t) ((v >> 8) & 0xff);
  p[3] = (std::uint8_t) (v & 0xff);
}
}

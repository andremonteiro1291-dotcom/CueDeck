#pragma once

#include "sync/LtcRoundTrip.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <optional>

namespace cuedeck::control
{
/** Decodifica MTC Quarter Frame (0xF1) e Full Frame SysEx. Fixture sintético — sem hardware. */
class MtcQuarterFrameDecoder
{
public:
  void reset() noexcept;

  /** Se um frame completo ficou pronto, devolve-o. */
  std::optional<cuedeck::sync::TimecodeFrame> handleMessage(const juce::MidiMessage& message);

  int piecesReceived() const noexcept { return pieces; }
  juce::String statusText() const;

private:
  int nibbles[8] {};
  bool seen[8] {};
  int pieces = 0;
  cuedeck::sync::TimecodeFrame last {};
  bool hasLast = false;
};
}

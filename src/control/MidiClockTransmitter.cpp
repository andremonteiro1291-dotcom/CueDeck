#include "control/MidiClockTransmitter.h"

#include <algorithm>
#include <cmath>

namespace cuedeck::control
{
void MidiClockTransmitter::setEnabled(bool shouldEnable) noexcept
{
  enabled = shouldEnable;
  if (! enabled)
  {
    running = false;
    phaseSec = 0.0;
  }
}

void MidiClockTransmitter::setBpm(double nextBpm) noexcept
{
  bpmValue = std::clamp(nextBpm, 20.0, 300.0);
}

void MidiClockTransmitter::setSendCallback(SendFn callback)
{
  send = std::move(callback);
}

std::vector<juce::MidiMessage> MidiClockTransmitter::start()
{
  std::vector<juce::MidiMessage> out;
  if (! enabled)
    return out;
  running = true;
  phaseSec = 0.0;
  ticks = 0;
  const juce::uint8 startMsg[] = { 0xFA };
  const auto msg = juce::MidiMessage(startMsg, 1);
  out.push_back(msg);
  if (send)
    send(msg);
  return out;
}

std::vector<juce::MidiMessage> MidiClockTransmitter::continuePlayback()
{
  std::vector<juce::MidiMessage> out;
  if (! enabled)
    return out;
  running = true;
  // Mantém ticks e phase — Continue não reinicia a posição musical.
  const juce::uint8 contMsg[] = { 0xFB };
  const auto msg = juce::MidiMessage(contMsg, 1);
  out.push_back(msg);
  if (send)
    send(msg);
  return out;
}

std::vector<juce::MidiMessage> MidiClockTransmitter::stop()
{
  std::vector<juce::MidiMessage> out;
  if (! running)
  {
    phaseSec = 0.0;
    return out;
  }
  running = false;
  phaseSec = 0.0;
  const juce::uint8 stopMsg[] = { 0xFC };
  const auto msg = juce::MidiMessage(stopMsg, 1);
  out.push_back(msg);
  if (send)
    send(msg);
  return out;
}

std::vector<juce::MidiMessage> MidiClockTransmitter::advance(double deltaSec)
{
  std::vector<juce::MidiMessage> out;
  if (! enabled || ! running || deltaSec <= 0.0 || bpmValue <= 0.0)
    return out;

  // 24 ticks / semínima → intervalo = 60 / (bpm * 24)
  const double tickSec = 60.0 / (bpmValue * 24.0);
  phaseSec += deltaSec;
  while (phaseSec >= tickSec)
  {
    phaseSec -= tickSec;
    ++ticks;
    const juce::uint8 clockMsg[] = { 0xF8 };
    const auto msg = juce::MidiMessage(clockMsg, 1);
    out.push_back(msg);
    if (send)
      send(msg);
  }
  return out;
}
}

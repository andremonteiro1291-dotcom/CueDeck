#include "control/MmcCommandDecoder.h"
#include "app/Utf8.h"

namespace cuedeck::control
{
std::optional<MmcDecoded> MmcCommandDecoder::handleMessage(const juce::MidiMessage& message) const noexcept
{
  if (! message.isSysEx())
    return std::nullopt;

  const auto* data = message.getSysExData();
  const int n = message.getSysExDataSize();
  // JUCE: [7F, device, 06, cmd, ...]
  if (data == nullptr || n < 4)
    return std::nullopt;
  if ((uint8_t) data[0] != 0x7F)
    return std::nullopt;
  if ((uint8_t) data[2] != 0x06) // MMC
    return std::nullopt;

  const auto cmd = (uint8_t) data[3];
  MmcDecoded decoded;
  switch (cmd)
  {
    case 0x01:
      decoded.command = MmcCommand::Stop;
      lastStatus = cuedeck::u8s(u8"MMC STOP recebido (sintético).");
      return decoded;
    case 0x02:
      decoded.command = MmcCommand::Play;
      lastStatus = cuedeck::u8s(u8"MMC PLAY → resumeAll (não é GO de cue).");
      return decoded;
    case 0x09:
      decoded.command = MmcCommand::Pause;
      lastStatus = cuedeck::u8s(u8"MMC PAUSE recebido (sintético).");
      return decoded;
    case 0x03: // Deferred Play
      decoded.command = MmcCommand::Refused;
      lastStatus = cuedeck::u8s(u8"MMC Deferred Play reconhecido e recusado (não implementado).");
      return decoded;
    case 0x04: // Fast Forward
      decoded.command = MmcCommand::Refused;
      lastStatus = cuedeck::u8s(u8"MMC Fast Forward reconhecido e recusado (não implementado).");
      return decoded;
    case 0x05: // Rewind
      decoded.command = MmcCommand::Refused;
      lastStatus = cuedeck::u8s(u8"MMC Rewind reconhecido e recusado (não implementado).");
      return decoded;
    case 0x06: // Record Strobe
    case 0x07: // Record Exit
    case 0x08: // Record Pause
      decoded.command = MmcCommand::Refused;
      lastStatus = cuedeck::u8s(u8"MMC Record 0x")
                   + juce::String::toHexString((int) cmd)
                   + cuedeck::u8s(u8" reconhecido e recusado (não implementado).");
      return decoded;
    case 0x44: // Locate (e variantes com payload)
      decoded.command = MmcCommand::Refused;
      lastStatus = cuedeck::u8s(u8"MMC LOCATE reconhecido e recusado (não implementado).");
      return decoded;
    default:
      lastStatus = cuedeck::u8s(u8"MMC: comando não mapeado 0x")
                   + juce::String::toHexString((int) cmd);
      return std::nullopt;
  }
}

juce::String MmcCommandDecoder::statusText() const
{
  return lastStatus;
}
}

#include "control/MscCommandDecoder.h"
#include "app/Utf8.h"

namespace cuedeck::control
{
std::optional<MscCommand> MscCommandDecoder::handleMessage(const juce::MidiMessage& message) const noexcept
{
  if (! message.isSysEx())
    return std::nullopt;

  const auto* data = message.getSysExData();
  const int n = message.getSysExDataSize();
  // JUCE SysEx data exclui F0/F7: [7F, device, 02, format, cmd, ...]
  if (data == nullptr || n < 5)
    return std::nullopt;
  if ((uint8_t) data[0] != 0x7F)
    return std::nullopt;
  // data[1] = device id (qualquer, incl. 0x7F broadcast)
  if ((uint8_t) data[2] != 0x02) // MSC
    return std::nullopt;
  if ((uint8_t) data[3] != 0x10) // Sound
    return std::nullopt;

  const auto cmd = (uint8_t) data[4];
  switch (cmd)
  {
    case 0x01:
      lastStatus = cuedeck::u8s(u8"MSC Sound GO recebido (sintético).");
      return MscCommand::Go;
    case 0x02:
      lastStatus = cuedeck::u8s(u8"MSC Sound STOP recebido (sintético).");
      return MscCommand::Stop;
    case 0x03:
      lastStatus = cuedeck::u8s(u8"MSC Sound RESUME recebido (sintético).");
      return MscCommand::Resume;
    default:
      lastStatus = cuedeck::u8s(u8"MSC Sound: comando não mapeado 0x")
                   + juce::String::toHexString((int) cmd);
      return std::nullopt;
  }
}

juce::String MscCommandDecoder::statusText() const
{
  return lastStatus;
}
}

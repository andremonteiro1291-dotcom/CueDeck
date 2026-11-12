#include "control/MscCommandDecoder.h"
#include "app/Utf8.h"

namespace cuedeck::control
{
namespace
{
juce::String parseAsciiField(const juce::uint8* data, int n, int start, int& next) noexcept
{
  next = start;
  if (data == nullptr || start >= n)
    return {};
  juce::String out;
  for (int i = start; i < n; ++i)
  {
    const auto b = (uint8_t) data[i];
    if (b == 0x00)
    {
      next = i + 1; // byte a seguir ao separador
      break;
    }
    // Campo MSC: ASCII imprimível. Ignorar bytes altos.
    if (b < 0x20 || b > 0x7E)
    {
      next = i;
      break;
    }
    out += (juce::juce_wchar) b;
    next = i + 1;
  }
  return out.trim();
}

void fillQFields(MscDecoded& decoded, const juce::uint8* data, int n) noexcept
{
  int pos = 5;
  decoded.cueNumber = parseAsciiField(data, n, pos, pos);
  decoded.cueList = parseAsciiField(data, n, pos, pos);
  decoded.cuePath = parseAsciiField(data, n, pos, pos);
  // Lista única do projecto: vazio ou "1". Outros valores = recusa honesta.
  if (decoded.cueList.isNotEmpty() && decoded.cueList != "1")
    decoded.unsupportedCueList = true;
  if (decoded.cuePath.isNotEmpty())
    decoded.unsupportedCuePath = true;
}
}

std::optional<MscDecoded> MscCommandDecoder::handleMessage(const juce::MidiMessage& message) const noexcept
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
  {
    const auto fmt = (uint8_t) data[3];
    if (fmt == 0x01)
      lastStatus = cuedeck::u8s(u8"MSC Lighting reconhecido e recusado (só Sound neste marco).");
    else if (fmt == 0x7F)
      lastStatus = cuedeck::u8s(u8"MSC All-types reconhecido e recusado (só Sound neste marco).");
    else
      lastStatus = cuedeck::u8s(u8"MSC: formato 0x")
                   + juce::String::toHexString((int) fmt)
                   + cuedeck::u8s(u8" não suportado (só Sound 0x10).");
    return std::nullopt;
  }

  const auto cmd = (uint8_t) data[4];
  MscDecoded decoded;
  fillQFields(decoded, data, n);

  switch (cmd)
  {
    case 0x01:
      decoded.command = MscCommand::Go;
      if (decoded.unsupportedCuePath)
      {
        lastStatus = cuedeck::u8s(u8"MSC Sound GO: Q_path «") + decoded.cuePath
                     + cuedeck::u8s(u8"» não suportado neste marco.");
      }
      else if (decoded.unsupportedCueList)
      {
        lastStatus = cuedeck::u8s(u8"MSC Sound GO: Q_list «") + decoded.cueList
                     + cuedeck::u8s(u8"» não suportado (só lista 1).");
      }
      else if (decoded.cueNumber.isNotEmpty())
      {
        lastStatus = cuedeck::u8s(u8"MSC Sound GO Q_number=") + decoded.cueNumber
                     + (decoded.cueList.isNotEmpty()
                          ? (cuedeck::u8s(u8" Q_list=") + decoded.cueList)
                          : juce::String());
      }
      else
      {
        lastStatus = cuedeck::u8s(u8"MSC Sound GO recebido (sintético).");
      }
      return decoded;
    case 0x02:
      decoded.command = MscCommand::Stop;
      lastStatus = cuedeck::u8s(u8"MSC Sound STOP recebido (sintético).");
      return decoded;
    case 0x03:
      decoded.command = MscCommand::Resume;
      lastStatus = cuedeck::u8s(u8"MSC Sound RESUME recebido (sintético).");
      return decoded;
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

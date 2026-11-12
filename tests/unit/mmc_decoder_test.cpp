#include "control/MmcCommandDecoder.h"

#include <iostream>

static juce::MidiMessage makeMmc(uint8_t device, uint8_t cmd)
{
  uint8_t payload[] = { 0x7F, device, 0x06, cmd };
  return juce::MidiMessage::createSysExMessage(payload, (int) sizeof(payload));
}

int main()
{
  cuedeck::control::MmcCommandDecoder dec;

  auto stop = dec.handleMessage(makeMmc(0x7F, 0x01));
  if (! stop || stop->command != cuedeck::control::MmcCommand::Stop)
  {
    std::cerr << "MMC STOP falhou\n";
    return 1;
  }

  auto play = dec.handleMessage(makeMmc(0x01, 0x02));
  if (! play || play->command != cuedeck::control::MmcCommand::Play)
  {
    std::cerr << "MMC PLAY falhou\n";
    return 1;
  }

  auto pause = dec.handleMessage(makeMmc(0x7F, 0x09));
  if (! pause || pause->command != cuedeck::control::MmcCommand::Pause)
  {
    std::cerr << "MMC PAUSE falhou\n";
    return 1;
  }

  auto locate = dec.handleMessage(makeMmc(0x7F, 0x44));
  if (! locate || locate->command != cuedeck::control::MmcCommand::Refused)
  {
    std::cerr << "MMC LOCATE deve ser reconhecido e recusado\n";
    return 1;
  }
  if (! dec.statusText().containsIgnoreCase("recusado")
      && ! dec.statusText().containsIgnoreCase("não implementado"))
  {
    std::cerr << "MMC LOCATE sem mensagem honesta\n";
    return 1;
  }

  auto ff = dec.handleMessage(makeMmc(0x7F, 0x04));
  if (! ff || ff->command != cuedeck::control::MmcCommand::Refused
      || ! dec.statusText().containsIgnoreCase("Fast Forward"))
  {
    std::cerr << "MMC Fast Forward deve ser recusado com estado honesto\n";
    return 1;
  }

  // MSC Sound não é MMC.
  uint8_t msc[] = { 0x7F, 0x7F, 0x02, 0x10, 0x01 };
  if (dec.handleMessage(juce::MidiMessage::createSysExMessage(msc, 5)))
  {
    std::cerr << "MSC não deve mapear para MMC\n";
    return 1;
  }

  std::cout << "mmc_decoder_ok\n";
  return 0;
}

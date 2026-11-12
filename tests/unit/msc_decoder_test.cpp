#include "control/MscCommandDecoder.h"

#include <iostream>

static juce::MidiMessage makeMscSound(uint8_t device, uint8_t cmd)
{
  // createSysEx: data sem F0/F7
  uint8_t payload[] = { 0x7F, device, 0x02, 0x10, cmd };
  return juce::MidiMessage::createSysExMessage(payload, (int) sizeof(payload));
}

int main()
{
  cuedeck::control::MscCommandDecoder dec;

  auto go = dec.handleMessage(makeMscSound(0x7F, 0x01));
  if (! go || *go != cuedeck::control::MscCommand::Go)
  {
    std::cerr << "MSC GO falhou\n";
    return 1;
  }

  auto stop = dec.handleMessage(makeMscSound(0x01, 0x02));
  if (! stop || *stop != cuedeck::control::MscCommand::Stop)
  {
    std::cerr << "MSC STOP falhou\n";
    return 1;
  }

  auto resume = dec.handleMessage(makeMscSound(0x7F, 0x03));
  if (! resume || *resume != cuedeck::control::MscCommand::Resume)
  {
    std::cerr << "MSC RESUME falhou\n";
    return 1;
  }

  // Lighting format 0x01 não dispara Sound.
  uint8_t lighting[] = { 0x7F, 0x7F, 0x02, 0x01, 0x01 };
  auto none = dec.handleMessage(juce::MidiMessage::createSysExMessage(lighting, 5));
  if (none)
  {
    std::cerr << "MSC lighting não deve mapear para Sound\n";
    return 1;
  }

  std::cout << "msc_decoder_ok\n";
  return 0;
}

#include "control/MscCommandDecoder.h"

#include <iostream>
#include <vector>

static juce::MidiMessage makeMscSound(uint8_t device, uint8_t cmd)
{
  // createSysEx: data sem F0/F7
  uint8_t payload[] = { 0x7F, device, 0x02, 0x10, cmd };
  return juce::MidiMessage::createSysExMessage(payload, (int) sizeof(payload));
}

static juce::MidiMessage makeMscGoWithQ(uint8_t device, const char* qNumber, const char* qList = nullptr)
{
  std::vector<uint8_t> payload { 0x7F, device, 0x02, 0x10, 0x01 };
  for (const char* p = qNumber; *p != '\0'; ++p)
    payload.push_back((uint8_t) *p);
  payload.push_back(0x00); // fim Q_number / início Q_list
  if (qList != nullptr)
  {
    for (const char* p = qList; *p != '\0'; ++p)
      payload.push_back((uint8_t) *p);
    payload.push_back(0x00);
  }
  return juce::MidiMessage::createSysExMessage(payload.data(), (int) payload.size());
}

int main()
{
  cuedeck::control::MscCommandDecoder dec;

  auto go = dec.handleMessage(makeMscSound(0x7F, 0x01));
  if (! go || go->command != cuedeck::control::MscCommand::Go || go->cueNumber.isNotEmpty())
  {
    std::cerr << "MSC GO falhou\n";
    return 1;
  }

  auto stop = dec.handleMessage(makeMscSound(0x01, 0x02));
  if (! stop || stop->command != cuedeck::control::MscCommand::Stop)
  {
    std::cerr << "MSC STOP falhou\n";
    return 1;
  }

  auto resume = dec.handleMessage(makeMscSound(0x7F, 0x03));
  if (! resume || resume->command != cuedeck::control::MscCommand::Resume)
  {
    std::cerr << "MSC RESUME falhou\n";
    return 1;
  }

  auto goQ = dec.handleMessage(makeMscGoWithQ(0x7F, "01"));
  if (! goQ || goQ->command != cuedeck::control::MscCommand::Go || goQ->cueNumber != "01")
  {
    std::cerr << "MSC GO Q_number falhou\n";
    return 1;
  }

  auto goDecimal = dec.handleMessage(makeMscGoWithQ(0x01, "1.5"));
  if (! goDecimal || goDecimal->cueNumber != "1.5")
  {
    std::cerr << "MSC GO Q_number decimal falhou\n";
    return 1;
  }

  auto goList1 = dec.handleMessage(makeMscGoWithQ(0x7F, "02", "1"));
  if (! goList1 || goList1->cueNumber != "02" || goList1->cueList != "1"
      || goList1->unsupportedCueList)
  {
    std::cerr << "MSC GO Q_list=1 falhou\n";
    return 1;
  }

  auto goBadList = dec.handleMessage(makeMscGoWithQ(0x7F, "03", "2"));
  if (! goBadList || ! goBadList->unsupportedCueList || goBadList->cueList != "2")
  {
    std::cerr << "MSC GO Q_list≠1 deveria marcar unsupported\n";
    return 1;
  }

  // Lighting format 0x01 não dispara Sound, mas actualiza estado honesto.
  uint8_t lighting[] = { 0x7F, 0x7F, 0x02, 0x01, 0x01 };
  auto none = dec.handleMessage(juce::MidiMessage::createSysExMessage(lighting, 5));
  if (none)
  {
    std::cerr << "MSC lighting não deve mapear para Sound\n";
    return 1;
  }
  if (! dec.statusText().containsIgnoreCase("Lighting")
      || ! dec.statusText().containsIgnoreCase("recusado"))
  {
    std::cerr << "MSC Lighting sem mensagem honesta\n";
    return 1;
  }

  // Q_path (terceiro campo) → recusa.
  {
    std::vector<uint8_t> payload { 0x7F, 0x7F, 0x02, 0x10, 0x01 };
    for (const char* p = "05"; *p; ++p)
      payload.push_back((uint8_t) *p);
    payload.push_back(0x00);
    payload.push_back('1');
    payload.push_back(0x00);
    for (const char* p = "A"; *p; ++p)
      payload.push_back((uint8_t) *p);
    payload.push_back(0x00);
    auto decoded = dec.handleMessage(
      juce::MidiMessage::createSysExMessage(payload.data(), (int) payload.size()));
    if (! decoded || ! decoded->unsupportedCuePath || decoded->cuePath != "A")
    {
      std::cerr << "MSC GO Q_path deveria marcar unsupported\n";
      return 1;
    }
  }

  std::cout << "msc_decoder_ok\n";
  return 0;
}

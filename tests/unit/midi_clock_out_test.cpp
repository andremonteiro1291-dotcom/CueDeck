#include "control/MidiClockTransmitter.h"

#include <cstdlib>
#include <iostream>

int main()
{
  cuedeck::control::MidiClockTransmitter tx;
  tx.setBpm(120.0);

  // Desligado: não gera.
  if (! tx.start().empty() || ! tx.advance(1.0).empty())
  {
    std::cerr << "Desligado não deve emitir\n";
    return EXIT_FAILURE;
  }

  tx.setEnabled(true);
  const auto startMsgs = tx.start();
  if (startMsgs.size() != 1 || (juce::uint8) startMsgs[0].getRawData()[0] != 0xFA)
  {
    std::cerr << "Start deveria emitir FA\n";
    return EXIT_FAILURE;
  }
  // 0.5 s a 120 BPM = 1 semínima = 24 ticks
  const auto msgs = tx.advance(0.5);
  if (msgs.size() != 24)
  {
    std::cerr << "Esperava 24 ticks, obteve " << msgs.size() << "\n";
    return EXIT_FAILURE;
  }
  for (const auto& m : msgs)
  {
    if (m.getRawDataSize() < 1 || (juce::uint8) m.getRawData()[0] != 0xF8)
    {
      std::cerr << "Mensagem não é F8\n";
      return EXIT_FAILURE;
    }
  }

  const auto stopMsgs = tx.stop();
  if (stopMsgs.size() != 1 || (juce::uint8) stopMsgs[0].getRawData()[0] != 0xFC)
  {
    std::cerr << "Stop deveria emitir FC\n";
    return EXIT_FAILURE;
  }
  if (! tx.advance(0.5).empty())
  {
    std::cerr << "Parado não deve emitir\n";
    return EXIT_FAILURE;
  }

  const auto before = tx.ticksSent();
  const auto cont = tx.continuePlayback();
  if (cont.size() != 1 || (juce::uint8) cont[0].getRawData()[0] != 0xFB)
  {
    std::cerr << "Continue deveria emitir FB\n";
    return EXIT_FAILURE;
  }
  if (tx.ticksSent() != before)
  {
    std::cerr << "Continue não deve zerar ticks\n";
    return EXIT_FAILURE;
  }

  std::cout << "midi_clock_out_ok\n";
  return EXIT_SUCCESS;
}

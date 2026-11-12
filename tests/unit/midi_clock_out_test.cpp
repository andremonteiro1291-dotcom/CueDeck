#include "control/MidiClockTransmitter.h"

#include <cstdlib>
#include <iostream>

int main()
{
  cuedeck::control::MidiClockTransmitter tx;
  tx.setBpm(120.0);

  // Desligado: não gera.
  tx.start();
  if (! tx.advance(1.0).empty())
  {
    std::cerr << "Desligado não deve emitir\n";
    return EXIT_FAILURE;
  }

  tx.setEnabled(true);
  tx.start();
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

  tx.stop();
  if (! tx.advance(0.5).empty())
  {
    std::cerr << "Parado não deve emitir\n";
    return EXIT_FAILURE;
  }

  std::cout << "midi_clock_out_ok\n";
  return EXIT_SUCCESS;
}

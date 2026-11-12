#include "control/MidiSendParser.h"

#include <iostream>

int main()
{
  auto note = cuedeck::control::parseMidiSendPath("note/36/1/100");
  if (! note || ! note->isNoteOn() || note->getNoteNumber() != 36)
  {
    std::cerr << "note MidiSend falhou\n";
    return 1;
  }
  auto cc = cuedeck::control::parseMidiSendPath("cc/16/2/64");
  if (! cc || ! cc->isController() || cc->getControllerNumber() != 16)
  {
    std::cerr << "cc MidiSend falhou\n";
    return 1;
  }
  if (cuedeck::control::parseMidiSendPath("wav/foo"))
  {
    std::cerr << "path inválido aceite\n";
    return 1;
  }
  std::cout << "midi_send_cue_ok\n";
  return 0;
}

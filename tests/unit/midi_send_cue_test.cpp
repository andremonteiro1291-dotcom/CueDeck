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
  auto noteOff = cuedeck::control::parseMidiSendPath("noteoff/36/1/0");
  if (! noteOff || ! noteOff->isNoteOff() || noteOff->getNoteNumber() != 36)
  {
    std::cerr << "noteoff MidiSend falhou\n";
    return 1;
  }
  auto pc = cuedeck::control::parseMidiSendPath("pc/12/3");
  if (! pc || ! pc->isProgramChange() || pc->getProgramChangeNumber() != 12
      || pc->getChannel() != 3)
  {
    std::cerr << "pc MidiSend falhou\n";
    return 1;
  }
  auto pb = cuedeck::control::parseMidiSendPath("pb/8192/1");
  if (! pb || ! pb->isPitchWheel() || pb->getPitchWheelValue() != 8192)
  {
    std::cerr << "pb MidiSend falhou\n";
    return 1;
  }
  auto cp = cuedeck::control::parseMidiSendPath("cp/64/2");
  if (! cp || ! cp->isChannelPressure() || cp->getChannelPressureValue() != 64)
  {
    std::cerr << "cp MidiSend falhou\n";
    return 1;
  }
  auto kp = cuedeck::control::parseMidiSendPath("kp/60/1/40");
  if (! kp || ! kp->isAftertouch() || kp->getNoteNumber() != 60
      || kp->getAfterTouchValue() != 40)
  {
    std::cerr << "kp MidiSend falhou\n";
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

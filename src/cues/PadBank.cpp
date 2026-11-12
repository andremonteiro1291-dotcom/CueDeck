#include "cues/PadBank.h"

namespace cuedeck::cues
{
std::vector<PadDefinition> PadBank::makeDemoPads()
{
  const char* names[] = {
    "Ambiente", "Abertura", "Voz", "Chuva",
    "Vento", "Transição", "Stinger", "Hit",
    "Tema A", "Tema B", "Aplauso", "Saída"
  };
  const char* colours[] = {
    "354152", "54C78A", "39BFD0", "7AA2F7",
    "54C78A", "39BFD0", "A78BFA", "E6B45D",
    "39BFD0", "54C78A", "A78BFA", "E6B45D"
  };
  const char* outs[] = {
    "PA", "PA", "PA + PALCO", "PA",
    "PALCO", "PA", "PA", "PA",
    "PA", "PA", "PA + PALCO", "PA"
  };

  std::vector<PadDefinition> result;
  for (int i = 0; i < 12; ++i)
  {
    PadDefinition p;
    p.number = i + 1;
    p.name = names[i];
    p.mediaPath = "assets/demo/sine_440.wav";
    p.busId = "bus.pa";
    p.colourHex = colours[i];
    p.durationSec = 8.0 + (i % 5);
    p.outputLabel = outs[i];
    result.push_back(p);
  }

  // Página 2 — mais 12 pads
  for (int i = 0; i < 12; ++i)
  {
    PadDefinition p;
    p.number = 13 + i;
    p.name = "Pad " + juce::String(13 + i);
    p.mediaPath = "assets/demo/sine_440.wav";
    p.busId = "bus.pa";
    p.colourHex = "354152";
    p.durationSec = 5.0;
    p.outputLabel = "PA";
    result.push_back(p);
  }
  return result;
}

void PadBank::setPads(std::vector<PadDefinition> next)
{
  pads = std::move(next);
}

std::vector<PadDefinition> PadBank::padsForCurrentPage() const
{
  std::vector<PadDefinition> out;
  const int start = page * 12;
  for (int i = 0; i < 12; ++i)
  {
    const int idx = start + i;
    if (idx < (int) pads.size())
      out.push_back(pads[(size_t) idx]);
  }
  return out;
}
}

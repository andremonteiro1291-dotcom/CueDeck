#include "cues/PadBank.h"
#include "app/Utf8.h"

namespace cuedeck::cues
{
std::vector<PadDefinition> PadBank::makeDemoPads()
{
  struct Spec
  {
    juce::String name;
    const char* media;
    const char* colour;
    const char* out;
    const char* bus;
    double duration;
  };

  const Spec page1[] = {
    { "Ambiente", "assets/demo/ambiente_sala.wav", "354152", "PA", "bus.pa", 8.0 },
    { "Abertura", "assets/demo/abertura.wav", "54C78A", "PA", "bus.pa", 6.0 },
    { "Voz", "assets/demo/voz_apresentacao.wav", "39BFD0", "PA + PALCO", "bus.pa", 4.0 },
    { "Chuva", "assets/demo/chuva.wav", "7AA2F7", "PA", "bus.pa", 6.0 },
    { "Vento", "assets/demo/vento.wav", "54C78A", "PALCO", "bus.palco", 5.0 },
    { cuedeck::u8s(u8"Transição"), "assets/demo/transicao.wav", "39BFD0", "PA", "bus.pa", 2.0 },
    { "Stinger", "assets/demo/stinger.wav", "A78BFA", "PA", "bus.pa", 1.2 },
    { "Hit", "assets/demo/hit.wav", "E6B45D", "PA", "bus.pa", 0.25 },
    { "Tema A", "assets/demo/tema_a.wav", "39BFD0", "PA", "bus.pa", 5.0 },
    { "Tema B", "assets/demo/tema_b.wav", "54C78A", "PA", "bus.pa", 5.0 },
    { "Aplauso", "assets/demo/aplauso.wav", "A78BFA", "PA + PALCO", "bus.pa", 3.5 },
    { cuedeck::u8s(u8"Saída"), "assets/demo/saida_cena.wav", "E6B45D", "PA", "bus.pa", 4.0 },
  };

  std::vector<PadDefinition> result;
  for (int i = 0; i < 12; ++i)
  {
    PadDefinition p;
    p.number = i + 1;
    p.name = page1[i].name;
    p.mediaPath = page1[i].media;
    p.busId = page1[i].bus;
    p.colourHex = page1[i].colour;
    p.durationSec = page1[i].duration;
    p.outputLabel = page1[i].out;
    result.push_back(p);
  }

  const char* page2Media[] = {
    "assets/demo/click_guia.wav", "assets/demo/stinger.wav", "assets/demo/hit.wav",
    "assets/demo/transicao.wav", "assets/demo/chuva.wav", "assets/demo/vento.wav",
    "assets/demo/tema_a.wav", "assets/demo/tema_b.wav", "assets/demo/aplauso.wav",
    "assets/demo/abertura.wav", "assets/demo/ambiente_sala.wav", "assets/demo/saida_cena.wav"
  };
  for (int i = 0; i < 12; ++i)
  {
    PadDefinition p;
    p.number = 13 + i;
    p.name = "Pad " + juce::String(13 + i);
    p.mediaPath = page2Media[i];
    p.busId = "bus.pa";
    p.colourHex = "354152";
    p.durationSec = 3.0;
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

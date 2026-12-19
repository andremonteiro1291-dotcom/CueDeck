#include "cues/PadBank.h"
#include "app/Utf8.h"

namespace cuedeck::cues
{
namespace
{
void ensurePadId(PadDefinition& p)
{
  if (p.id.isEmpty())
    p.id = "pad." + juce::String(p.number);
}
}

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
    { "Voz", "assets/demo/voz_apresentacao.wav", "39BFD0", "PA", "bus.pa", 4.0 },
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
  for (int i = 0; i < kPadsPerPage; ++i)
  {
    PadDefinition p;
    p.number = i + 1;
    p.id = "pad." + juce::String(p.number);
    p.name = page1[i].name;
    p.mediaPath = page1[i].media;
    p.busId = page1[i].bus;
    p.colourHex = page1[i].colour;
    p.durationSec = page1[i].duration;
    p.outputLabel = page1[i].out;
    p.mode = PadMode::Restart;
    result.push_back(p);
  }

  const char* page2Media[] = {
    "assets/demo/click_guia.wav", "assets/demo/stinger.wav", "assets/demo/hit.wav",
    "assets/demo/transicao.wav", "assets/demo/chuva.wav", "assets/demo/vento.wav",
    "assets/demo/tema_a.wav", "assets/demo/tema_b.wav", "assets/demo/aplauso.wav",
    "assets/demo/abertura.wav", "assets/demo/ambiente_sala.wav", "assets/demo/saida_cena.wav"
  };
  for (int i = 0; i < kPadsPerPage; ++i)
  {
    PadDefinition p;
    p.number = kPadsPerPage + 1 + i;
    p.id = "pad." + juce::String(p.number);
    p.name = "Pad " + juce::String(kPadsPerPage + 1 + i);
    p.mediaPath = page2Media[i];
    p.busId = "bus.pa";
    p.colourHex = "354152";
    p.durationSec = 3.0;
    p.outputLabel = "PA";
    p.mode = PadMode::Restart;
    result.push_back(p);
  }
  return result;
}

std::vector<PadDefinition> PadBank::makeEmptyPads(int count)
{
  std::vector<PadDefinition> result;
  for (int i = 0; i < count; ++i)
  {
    PadDefinition p;
    p.number = i + 1;
    p.id = "pad." + juce::String(p.number);
    p.name = "Pad " + juce::String(p.number);
    result.push_back(p);
  }
  return result;
}

void PadBank::setPads(std::vector<PadDefinition> next)
{
  for (auto& p : next)
    ensurePadId(p);
  pads = std::move(next);
  page = juce::jlimit(0, juce::jmax(0, pageCount() - 1), page);
}

int PadBank::pageCount() const noexcept
{
  if (pads.empty())
    return 1;
  return juce::jmax(1, ((int) pads.size() + kPadsPerPage - 1) / kPadsPerPage);
}

std::vector<PadDefinition> PadBank::padsForCurrentPage() const
{
  std::vector<PadDefinition> out;
  const int start = page * kPadsPerPage;
  for (int i = 0; i < kPadsPerPage; ++i)
  {
    const int idx = start + i;
    if (idx < (int) pads.size())
      out.push_back(pads[(size_t) idx]);
  }
  return out;
}

const PadDefinition* PadBank::findByNumber(int number) const
{
  for (const auto& p : pads)
    if (p.number == number)
      return &p;
  return nullptr;
}

PadDefinition* PadBank::findByNumberMutable(int number)
{
  for (auto& p : pads)
    if (p.number == number)
      return &p;
  return nullptr;
}
}

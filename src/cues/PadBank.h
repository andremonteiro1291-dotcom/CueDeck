#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::cues
{
enum class PadMode
{
  Restart,   // Reiniciar
  Overlay,   // Sobrepor
  Toggle,    // Tocar / parar
  WhileHeld  // Enquanto premido
};

inline juce::String padModeToString(PadMode m)
{
  switch (m)
  {
    case PadMode::Restart: return "Restart";
    case PadMode::Overlay: return "Overlay";
    case PadMode::Toggle: return "Toggle";
    case PadMode::WhileHeld: return "WhileHeld";
  }
  return "Restart";
}

inline PadMode padModeFromString(const juce::String& s)
{
  const auto k = s.trim();
  if (k.equalsIgnoreCase("Overlay")) return PadMode::Overlay;
  if (k.equalsIgnoreCase("Toggle")) return PadMode::Toggle;
  if (k.equalsIgnoreCase("WhileHeld")) return PadMode::WhileHeld;
  return PadMode::Restart;
}

struct PadDefinition
{
  juce::String id;
  int number = 1;
  juce::String name;
  juce::String mediaPath;
  juce::String busId { "bus.pa" };
  juce::String colourHex { "354152" };
  double durationSec = 10.0;
  juce::String outputLabel { "PA" };
  PadMode mode = PadMode::Restart;
};

class PadBank
{
public:
  static std::vector<PadDefinition> makeDemoPads();
  static std::vector<PadDefinition> makeEmptyPads(int count = 12);

  void setPads(std::vector<PadDefinition> next);
  const std::vector<PadDefinition>& getPads() const noexcept { return pads; }
  std::vector<PadDefinition>& getPadsMutable() noexcept { return pads; }
  int pageCount() const noexcept { return 2; }
  int currentPage() const noexcept { return page; }
  void setPage(int p) noexcept { page = juce::jlimit(0, pageCount() - 1, p); }

  /** Pads da página actual (até 12). */
  std::vector<PadDefinition> padsForCurrentPage() const;

  const PadDefinition* findByNumber(int number) const;
  PadDefinition* findByNumberMutable(int number);

private:
  std::vector<PadDefinition> pads;
  int page = 0;
};
}

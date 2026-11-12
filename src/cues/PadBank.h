#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::cues
{
struct PadDefinition
{
  int number = 1;
  juce::String name;
  juce::String mediaPath;
  juce::String busId { "bus.pa" };
  juce::String colourHex { "354152" };
  double durationSec = 10.0;
  juce::String outputLabel { "PA" };
};

class PadBank
{
public:
  static std::vector<PadDefinition> makeDemoPads();

  void setPads(std::vector<PadDefinition> next);
  const std::vector<PadDefinition>& getPads() const noexcept { return pads; }
  int pageCount() const noexcept { return 2; }
  int currentPage() const noexcept { return page; }
  void setPage(int p) noexcept { page = juce::jlimit(0, pageCount() - 1, p); }

  /** Pads da página actual (até 12). */
  std::vector<PadDefinition> padsForCurrentPage() const;

private:
  std::vector<PadDefinition> pads;
  int page = 0;
};
}

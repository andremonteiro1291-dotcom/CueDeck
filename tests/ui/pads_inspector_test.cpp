#include "ui/views/PadsView.h"
#include "ui/views/CueInspector.h"
#include "ui/LookAndFeelTokens.h"

#include <iostream>

namespace cuedeck::ui
{
struct PadsInspectorTestAccess
{
  static bool check(PadsView& pads, CueInspector& inspector)
  {
    int padTriggers = 0;
    pads.onPadTriggered = [&](const cuedeck::cues::PadDefinition& pad)
    {
      ++padTriggers;
    };

    if (pads.getPadCount() != 12) return false;

    cuedeck::cues::PadBank bank;
    bank.setPads({
      { .id = "pad.1", .number = 1, .name = "Pad 1", .mediaPath = "test.wav",
        .busId = "bus.pa", .colourHex = "#FF0000", .durationSec = 0.0 },
      { .id = "pad.2", .number = 2, .name = "Pad 2", .mediaPath = "test2.wav",
        .busId = "bus.pa", .colourHex = "#00FF00", .durationSec = 0.0 },
      { .id = "pad.3", .number = 3, .name = "Pad 3", .mediaPath = "test3.wav",
        .busId = "bus.palco", .colourHex = "#0000FF", .durationSec = 0.0 }
    });
    pads.refresh(bank, {});

    if (pads.getPadCount() != 12) return false;
    if (padTriggers != 0) return false;

    const auto& visible = pads.getVisiblePads();
    if (visible.size() != 3) return false;
    if (visible[0].number != 1 || visible[0].name != "Pad 1") return false;
    if (visible[1].number != 2 || visible[1].name != "Pad 2") return false;
    if (visible[2].number != 3 || visible[2].name != "Pad 3") return false;

    pads.onPadTriggered = [&](const cuedeck::cues::PadDefinition& pad)
    {
      ++padTriggers;
      if (pad.number == 2) inspector.setCue(nullptr);
    };
    pads.simulatePadClick(1);
    if (padTriggers != 1) return false;
    pads.simulatePadClick(1);
    if (padTriggers != 2) return false;

    return true;
  }
};

int runPadsInspectorChecks()
{
  cuedeck::ui::tokens::LookAndFeel theme;
  juce::Component workspace;
  workspace.setLookAndFeel(&theme);
  workspace.setSize(1280, 720);
  cuedeck::ui::PadsView padsView;
  cuedeck::ui::CueInspector inspector;
  workspace.addAndMakeVisible(padsView);
  workspace.addAndMakeVisible(inspector);
  padsView.setBounds(0, 0, 914, 720);
  inspector.setBounds(920, 0, 360, 720);

  if (! cuedeck::ui::PadsInspectorTestAccess::check(padsView, inspector))
  {
    std::cerr << "Pads/Inspector interaction regressed\n";
    workspace.setLookAndFeel(nullptr);
    return 1;
  }
  workspace.setLookAndFeel(nullptr);
  std::cout << "pads_inspector_ok\n";
  return 0;
}

} // namespace cuedeck::ui

int runPadsInspectorChecks() { return cuedeck::ui::runPadsInspectorChecks(); }
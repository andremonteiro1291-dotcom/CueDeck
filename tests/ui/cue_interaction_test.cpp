#include "ui/views/CuesView.h"
#include "ui/views/CueInspector.h"
#include "ui/LookAndFeelTokens.h"

#include <iostream>

namespace cuedeck::ui
{
struct CueInteractionTestAccess
{
  static bool check(CuesView& view, CueInspector& inspector,
                    const std::vector<cuedeck::persistence::CueDefinition>& cues)
  {
    int selections = 0, prepared = -1, played = 0, inserted = 0;
    view.onCueSelected = [&](int) { ++selections; };
    view.onArmStandby = [&](int index) { prepared = index; };
    view.onPlayCue = [&](int) { ++played; };
    view.onInsertBlankCue = [&] { ++inserted; };
    if (! CuesView::fileWarningFor(cues[8]).isEmpty()) return false;
    view.refresh(cues, 0, {});
    view.setStandbyIndex(0);
    view.list.selectRow(3);
    if (view.selectedIndex != 3 || selections != 1 || prepared != -1 || played != 0
        || view.list.getComponentForRowNumber(3) != nullptr) return false;
    for (int i = 0; i < 15; ++i) view.refresh(cues, 3, {});
    if (selections != 1 || view.list.getSelectedRow() != 3 || view.standbyIndex != 0) return false;
    auto reordered = cues;
    std::swap(reordered[3], reordered[5]);
    view.refresh(reordered, 5, {});
    if (view.selectedIndex != 5 || selections != 1 || view.cues[5].id != cues[3].id) return false;
    view.refresh(cues, 3, {});
    view.filterEditor.setText(cues[3].name, false);
    view.filterEditor.onTextChange();
    if (view.selectedIndex != 3 || view.list.getSelectedRow() != 0 || prepared != -1) return false;
    view.prepareButton.onClick();
    if (prepared != 3 || played != 0) return false;
    view.refresh({}, -1, {});
    view.keyPressed(juce::KeyPress('n', juce::ModifierKeys::ctrlModifier, 0), &view);
    if (inserted != 1) return false;
    view.filterEditor.setText({}, false);
    view.filterEditor.onTextChange();
    view.refresh(cues, 1, {});
    view.setStandbyIndex(0);
    inspector.setCue(&cues[1]);
    inspector.outputsTab.onClick();
    if (inspector.nameEditor.isVisible() || inspector.sendButtons.isEmpty()
        || ! inspector.sendButtons[0]->isVisible()) return false;
    inspector.notesTab.onClick();
    if (! inspector.notesEditor.isVisible() || inspector.sendButtons[0]->isVisible()) return false;
    inspector.generalTab.onClick();
    if (! inspector.nameEditor.isVisible() || inspector.notesEditor.isVisible()) return false;
    juce::String renamedId, renamedText;
    inspector.onNameChanged = [&](const juce::String& id, const juce::String& name)
    {
      renamedId = id; renamedText = name;
    };
    inspector.nameEditor.setText("Nome editado", false);
    inspector.nameEditor.focusLost(juce::Component::focusChangedByMouseClick);
    inspector.setCue(&cues[2]);
    if (renamedId != cues[1].id || renamedText != "Nome editado") return false;
    inspector.onNameChanged = nullptr;
    inspector.setCue(&cues[1]);
    view.onCueSelected = nullptr;
    view.onArmStandby = nullptr;
    view.onPlayCue = nullptr;
    view.onInsertBlankCue = nullptr;
    return true;
  }
};
}

int runCueInteractionChecks()
{
  cuedeck::ui::tokens::LookAndFeel theme;
  juce::Component workspace;
  workspace.setLookAndFeel(&theme);
  workspace.setSize(1280, 720);
  cuedeck::ui::CuesView cuesView;
  cuedeck::ui::CueInspector inspector;
  workspace.addAndMakeVisible(cuesView);
  workspace.addAndMakeVisible(inspector);
  cuesView.setBounds(0, 0, 914, 720);
  inspector.setBounds(920, 0, 360, 720);
  const auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  cuesView.setOutputBuses(project.buses);
  inspector.setOutputBuses(project.buses);
  if (! cuedeck::ui::CueInteractionTestAccess::check(cuesView, inspector, project.cues))
  {
    std::cerr << "Cue selection, refresh or inspector navigation regressed\n";
    workspace.setLookAndFeel(nullptr);
    return 1;
  }
  cuedeck::audio::VoiceSnapshot playing, paused;
  playing.cueId = project.cues[0].id;
  playing.playing = true;
  playing.positionSec = 3.6;
  playing.lengthSec = 8.0;
  playing.progress = 0.45;
  paused.cueId = project.cues[2].id;
  paused.positionSec = 1.1;
  paused.lengthSec = 4.0;
  paused.progress = 0.275;
  cuesView.refresh(project.cues, 1, { playing, paused });
  cuesView.setStandbyIndex(3);
  const auto folder = juce::File(CUEDECK_SOURCE_DIR).getChildFile("build/ui-preview");
  if (! folder.createDirectory()) return 2;
  juce::Thread::sleep(120);
  const auto image = workspace.createComponentSnapshot(workspace.getLocalBounds());
  const auto file = folder.getChildFile("cues-workspace.png");
  file.deleteFile();
  auto stream = file.createOutputStream();
  if (! stream || ! juce::PNGImageFormat().writeImageToStream(image, *stream)) return 3;
  cuesView.setSize(520, 540);
  if (cuesView.getHeight() < 1) return 4;
  workspace.setLookAndFeel(nullptr);
  std::cout << "cue_interaction_ok\n";
  return 0;
}

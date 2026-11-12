#include "persistence/ProjectStore.h"

#include <iostream>

int main()
{
  cuedeck::persistence::ProjectStore store;
  store.setProject(cuedeck::persistence::ProjectStore::makeDemoProject());
  store.getProjectMutable().editor.setEditMode("ripple");
  store.getProjectMutable().midiInputDeviceId = "midi.test.device";
  store.getProjectMutable().midiInputDeviceName = "Teclado de teste";

  const auto temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                      .getChildFile("cuedeck_roundtrip_test.json");

  juce::String error;
  if (! store.saveToFile(temp, error))
  {
    std::cerr << "save falhou: " << error << "\n";
    return 1;
  }

  cuedeck::persistence::ProjectStore loaded;
  if (! loaded.loadFromFile(temp, error))
  {
    std::cerr << "load falhou: " << error << "\n";
    return 1;
  }

  const auto& a = store.getProject();
  const auto& b = loaded.getProject();
  if (a.name != b.name || a.sampleRate != b.sampleRate || a.cues.size() != b.cues.size()
      || a.buses.size() != b.buses.size() || a.routing.size() != b.routing.size())
  {
    std::cerr << "Round-trip divergente\n";
    return 1;
  }

  if (loaded.isDirty())
  {
    std::cerr << "Load não deve ficar dirty\n";
    return 1;
  }

  if (b.editor.editMode() != "ripple")
  {
    std::cerr << "A chave editor não sobreviveu ao save/load\n";
    return 1;
  }

  if (b.midiInputDeviceId != "midi.test.device"
      || b.midiInputDeviceName != "Teclado de teste")
  {
    std::cerr << "A preferência MIDI não sobreviveu ao save/load\n";
    return 1;
  }

  temp.deleteFile();
  std::cout << "project_roundtrip_ok\n";
  return 0;
}

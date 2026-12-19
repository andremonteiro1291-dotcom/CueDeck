#include "persistence/ProjectStore.h"

#include <cmath>
#include <iostream>

int main()
{
  {
    auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
    auto& cue = project.cues.front();
    const auto id = cue.id;
    cue.pluginChain.plugins = {
      { "plugin-a", "Equalizador", "VST3:test.eq", "estado-A", false },
      { "plugin-b", "Compressor", "VST3:test.comp", "estado-B", true }
    };
    cue.gainDb = -6.0;
    cue.busSends = { { "bus.pa", -6.0 }, { "bus.palco", -12.0 } };
    project.buses.front().name = "Sala principal";
    project.buses.front().pluginChain.plugins = cue.pluginChain.plugins;
    project.routing.front() = { "bus.pa", "dev.slot.0", "Interface de teste", { 2, 3 } };
    cuedeck::persistence::ProjectStore source, copy;
    source.setProject(project);
    source.updateSelectedCueGainFade(id, -3.0, 0.5);
    juce::String reason;
    if (! copy.fromVar(source.toVar(), reason)) return 1;
    const auto& restored = copy.getProject();
    const auto& plugins = restored.cues.front().pluginChain.plugins;
    if (plugins.size() != 2 || plugins[0].id != "plugin-a"
        || plugins[0].pluginIdentifier != "VST3:test.eq"
        || plugins[0].stateXml != "estado-A" || plugins[0].enabled
        || plugins[1].id != "plugin-b" || ! plugins[1].enabled)
    {
      std::cerr << "Plugin chain state or order lost\n";
      return 1;
    }
    const auto& outputPlugins = restored.buses.front().pluginChain.plugins;
    if (outputPlugins.size() != 2 || outputPlugins[0].id != "plugin-a"
        || outputPlugins[0].enabled || outputPlugins[1].stateXml != "estado-B")
    {
      std::cerr << "Output plugin chain lost\n";
      return 1;
    }
    const auto& sends = restored.cues.front().busSends;
    // updateSelectedCueGainFade só altera gainDb da cue (não espelha para busSends).
    if (sends.size() != 2 || sends[0].gainDb != -6.0 || sends[1].gainDb != -12.0
        || std::abs(restored.cues.front().gainDb - (-3.0)) > 1.0e-9
        || restored.buses.front().name != "Sala principal"
        || restored.routing.front().deviceEndpointId != "dev.slot.0"
        || restored.routing.front().channels != std::vector<int>({ 2, 3 }))
    {
      std::cerr << "Output configuration or independent send levels lost\n";
      return 1;
    }
  }

  // Migração legado dev.primary/dev.secondary → slots + deviceSlots.
  {
    auto project = cuedeck::persistence::ProjectStore::makeBlankProject();
    project.deviceSlots.clear();
    project.routing = {
      { "bus.pa", "dev.primary", "Placa A", { 0, 1 } },
      { "bus.click", "dev.secondary", "Placa B", { 0, 1 } }
    };
    cuedeck::persistence::ProjectStore source, copy;
    source.setProject(project);
    juce::String reason;
    if (! copy.fromVar(source.toVar(), reason))
      return 30;
    const auto& restored = copy.getProject();
    if (restored.deviceSlots.size() != (size_t) cuedeck::persistence::kMaxDeviceSlots
        || restored.routing[0].deviceEndpointId != "dev.slot.0"
        || restored.routing[1].deviceEndpointId != "dev.slot.1"
        || restored.deviceSlots[0].deviceName != "Placa A"
        || restored.deviceSlots[1].deviceName != "Placa B"
        || ! restored.deviceSlots[0].isMasterClock
        || restored.deviceSlots[1].isMasterClock)
    {
      std::cerr << "Migração de endpoints legados falhou\n";
      return 31;
    }
  }
  cuedeck::persistence::ProjectStore store;
  store.setProject(cuedeck::persistence::ProjectStore::makeDemoProject());
  store.getProjectMutable().midiInputDeviceId = "midi.test.device";
  store.getProjectMutable().midiInputDeviceName = "Teclado de teste";
  store.getProjectMutable().midiOutputDeviceId = "midi.out.test";
  store.getProjectMutable().midiOutputDeviceName = "Feedback de teste";
  store.getProjectMutable().midiClockOutEnabled = true;
  store.getProjectMutable().midiClockOutBpm = 128.0;
  store.getProjectMutable().primaryClockLossPolicy = "StopAll";
  store.getProjectMutable().stopAllFadeSec = 0.25;
  {
    store.getProjectMutable().snapshots.clear();
    cuedeck::persistence::SnapshotDefinition snap;
    snap.id = "snap.test";
    snap.name = "Teste";
    snap.busGains.push_back({ "bus.pa", -3.0 });
    store.getProjectMutable().snapshots.push_back(snap);
  }
  store.getProjectMutable().midiBindings.push_back({ "note", 72, 0, "Panic" });
  store.getProjectMutable().midiBindings.push_back({ "cc", 20, 1, "Go" });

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

  if (b.midiInputDeviceId != "midi.test.device"
      || b.midiInputDeviceName != "Teclado de teste"
      || b.midiOutputDeviceId != "midi.out.test"
      || b.midiOutputDeviceName != "Feedback de teste"
      || ! b.midiClockOutEnabled
      || std::abs(b.midiClockOutBpm - 128.0) > 1.0e-9
      || b.primaryClockLossPolicy != "StopAll"
      || std::abs(b.stopAllFadeSec - 0.25) > 1.0e-9)
  {
    std::cerr << "A preferência MIDI/stop fade não sobreviveu ao save/load\n";
    return 1;
  }

  if (b.midiBindings.size() != 2
      || b.midiBindings[0].kind != "note"
      || b.midiBindings[0].number != 72
      || b.midiBindings[0].command != "Panic"
      || b.midiBindings[1].kind != "cc"
      || b.midiBindings[1].number != 20
      || b.midiBindings[1].channel != 1)
  {
    std::cerr << "midiBindings não sobreviveram ao save/load\n";
    return 1;
  }

  if (b.snapshots.size() != 1
      || b.snapshots[0].id != "snap.test"
      || b.snapshots[0].busGains.size() != 1
      || b.snapshots[0].busGains[0].busId != "bus.pa")
  {
    std::cerr << "snapshots não sobreviveram ao save/load\n";
    return 1;
  }

  {
    cuedeck::persistence::ProjectStore mut;
    mut.setProject(b);
    const auto id = mut.getProject().cues.front().id;
    if (! mut.updateCueColour(id, "#e85d5d")
        || ! mut.getProject().cues.front().colourHex.equalsIgnoreCase("E85D5D"))
    {
      std::cerr << "updateCueColour falhou\n";
      return 1;
    }
    if (! mut.updateCueNotes(id, "nota de ensaio")
        || mut.getProject().cues.front().notes != "nota de ensaio")
    {
      std::cerr << "updateCueNotes falhou\n";
      return 1;
    }
    if (mut.insertStopCue(-1).isEmpty()
        || mut.insertPauseCue(-1).isEmpty()
        || mut.insertResumeCue(-1).isEmpty())
    {
      std::cerr << "insert Stop/Pause/Resume falhou\n";
      return 1;
    }
    const auto before = mut.getProject().cues.size();
    const auto dupId = mut.duplicateCue(id);
    if (dupId.isEmpty() || mut.getProject().cues.size() != before + 1)
    {
      std::cerr << "duplicateCue falhou\n";
      return 1;
    }
    if (! mut.moveCue(dupId, -1))
    {
      std::cerr << "moveCue falhou\n";
      return 1;
    }
    mut.renumberCuesSequential();
    if (mut.getProject().cues.front().number != "01")
    {
      std::cerr << "renumberCuesSequential falhou\n";
      return 1;
    }
    if (! mut.cycleCueTransition(mut.getProject().cues.front().id)
        || mut.getProject().cues.front().transition != "AutoContinue")
    {
      std::cerr << "cycleCueTransition falhou\n";
      return 1;
    }
    // Manual → Continue → Follow → TIME → Manual; TIME + entryDelaySec persistem.
    {
      const auto tid = mut.getProject().cues.front().id;
      if (! mut.cycleCueTransition(tid)
          || mut.getProject().cues.front().transition != "AutoFollow"
          || ! mut.cycleCueTransition(tid)
          || mut.getProject().cues.front().transition != "Time"
          || ! mut.updateCueRegion(tid, 0.0, 0.0, 0.0, 0.0, false, "Time", 0.0)
          || std::abs(mut.getProject().cues.front().entryDelaySec) > 1.0e-9)
      {
        std::cerr << "cycle TIME / entryDelay 0 (≡ Continue) falhou\n";
        return 1;
      }
      if (! mut.updateCueRegion(tid, 0.0, 0.0, 0.0, 0.0, false, "Time", 2.5)
          || std::abs(mut.getProject().cues.front().entryDelaySec - 2.5) > 1.0e-9)
      {
        std::cerr << "updateCueRegion entryDelaySec falhou\n";
        return 1;
      }
      juce::String rtReason;
      cuedeck::persistence::ProjectStore rtCopy;
      if (! rtCopy.fromVar(mut.toVar(), rtReason)
          || rtCopy.getProject().cues.front().transition != "Time"
          || std::abs(rtCopy.getProject().cues.front().entryDelaySec - 2.5) > 1.0e-9)
      {
        std::cerr << "entryDelaySec não sobreviveu ao toVar/fromVar\n";
        return 1;
      }
      if (! mut.cycleCueTransition(tid)
          || mut.getProject().cues.front().transition != "Manual")
      {
        std::cerr << "cycle TIME → Manual falhou\n";
        return 1;
      }
    }
    if (! mut.removeCue(id) || mut.getProject().cues.size() != before)
    {
      std::cerr << "removeCue falhou\n";
      return 1;
    }
  }

  // Segundo save: deve criar .bak1 com o conteúdo anterior.
  const auto nameBeforeSecondSave = store.getProject().name;
  store.getProjectMutable().name = "Depois do backup";
  store.markDirty();
  if (! store.saveToFile(temp, error))
  {
    std::cerr << "segundo save falhou: " << error << "\n";
    return 1;
  }
  const auto bak1 = temp.getSiblingFile(temp.getFileName() + ".bak1");
  if (! bak1.existsAsFile())
  {
    std::cerr << "backup .bak1 em falta após segundo save\n";
    return 1;
  }

  cuedeck::persistence::ProjectStore restored;
  if (! restored.restoreFromLatestBackup(temp, error))
  {
    std::cerr << "restoreFromLatestBackup falhou: " << error << "\n";
    return 1;
  }
  if (restored.getProject().name != nameBeforeSecondSave)
  {
    std::cerr << "restore não devolveu o .bak1 (nome divergente)\n";
    return 1;
  }

  bak1.deleteFile();
  temp.deleteFile();

  {
    const auto blank = cuedeck::persistence::ProjectStore::makeBlankProject();
    if (! blank.cues.empty() || ! blank.snapshots.empty() || blank.buses.size() < 5
        || blank.routing.size() < 5)
    {
      std::cerr << "makeBlankProject deve ter buses/routing e zero cues/snapshots\n";
      return 1;
    }
  }

  std::cout << "project_roundtrip_ok\n";
  return 0;
}

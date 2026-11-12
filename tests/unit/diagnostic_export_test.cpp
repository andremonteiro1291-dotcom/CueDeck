#include "diagnostics/DiagnosticExport.h"
#include "app/Utf8.h"

#include <iostream>

int main()
{
  cuedeck::diagnostics::DiagnosticSnapshot snap;
  snap.osName = "test-os";
  snap.projectName = "Show Demo";
  snap.projectPath = "C:/tmp/show.json";
  snap.sessionMode = "Ensaio";
  snap.cueCount = 7;
  snap.snapshotCount = 2;
  snap.deviceStatus = "PA OK";
  snap.secondaryOverflowFrames = 3;
  snap.secondaryUnderflowBlocks = 1;
  snap.vstProbeStatus = "NotConfigured — host desactivado · em processo (sem OOP)";
  snap.timecodeFps = 25;
  snap.timecodeLocked = false;
  snap.sampleRate = 48000;
  snap.bufferSize = 256;
  snap.maxVoices = 16;
  snap.primaryOpen = true;
  snap.preflightLines.add("ok.demo");
  snap.midiMapLines.add("note #36 ch0 → Go");
  snap.projectDirty = true;
  snap.panicked = false;

  const auto out = juce::File::getSpecialLocation(juce::File::tempDirectory)
                     .getChildFile("cuedeck_diag_test.md");
  juce::String error;
  if (! cuedeck::diagnostics::writeDiagnosticReport(out, snap, error))
  {
    std::cerr << "write falhou: " << error << "\n";
    return 1;
  }
  const auto text = out.loadFileAsString();
  if (! text.contains("48000") || ! text.contains("PA OK") || ! text.contains("ok.demo")
      || ! text.contains("Show Demo") || ! text.contains("Ensaio") || ! text.contains("Cues: 7")
      || ! text.contains("Mapa MIDI") || ! text.contains("note #36")
      || ! text.contains("Por guardar: sim") || ! text.contains("PANIC: não")
      || ! text.contains("C:/tmp/show.json")
      || ! text.contains("ASRC overflow (frames): 3")
      || ! text.contains("ASRC underflow (blocos): 1")
      || ! text.contains("NotConfigured")
      || ! text.contains("TC interno")
      || ! text.contains("25 fps"))
  {
    std::cerr << "conteúdo do diagnóstico incompleto\n";
    return 1;
  }
  // LOCK = frame LTC fixture (software); não inventar «fonte externa» / cert HW.
  snap.timecodeLocked = true;
  if (! cuedeck::diagnostics::writeDiagnosticReport(out, snap, error))
  {
    std::cerr << "write LOCK falhou: " << error << "\n";
    return 1;
  }
  const auto lockedText = out.loadFileAsString();
  if (! lockedText.contains(cuedeck::u8s(u8"LOCK (frame LTC fixture — sem HW)"))
      || lockedText.contains("fonte externa"))
  {
    std::cerr << "diagnóstico LOCK desonesto ou incompleto\n";
    return 1;
  }
  out.deleteFile();
  std::cout << "diagnostic_export_ok\n";
  return 0;
}

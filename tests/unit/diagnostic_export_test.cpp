#include "diagnostics/DiagnosticExport.h"

#include <iostream>

int main()
{
  cuedeck::diagnostics::DiagnosticSnapshot snap;
  snap.osName = "test-os";
  snap.projectName = "Show Demo";
  snap.sessionMode = "Ensaio";
  snap.cueCount = 7;
  snap.snapshotCount = 2;
  snap.deviceStatus = "PA OK";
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
      || ! text.contains("Por guardar: sim") || ! text.contains("PANIC: não"))
  {
    std::cerr << "conteúdo do diagnóstico incompleto\n";
    return 1;
  }
  out.deleteFile();
  std::cout << "diagnostic_export_ok\n";
  return 0;
}

#include "diagnostics/DiagnosticExport.h"
#include "app/Utf8.h"

namespace cuedeck::diagnostics
{
bool writeDiagnosticReport(const juce::File& outFile,
                           const DiagnosticSnapshot& snap,
                           juce::String& error)
{
  juce::String text;
  text << cuedeck::u8s(u8"# CueDeck — diagnóstico local\n\n");
  text << cuedeck::u8s(u8"Gerado: ") << juce::Time::getCurrentTime().toString(true, true, true, true) << "\n";
  text << cuedeck::u8s(u8"Versão: ") << snap.appVersion << "\n";
  text << "SO: " << snap.osName << "\n";
  text << cuedeck::u8s(u8"Projecto: ") << (snap.projectName.isNotEmpty() ? snap.projectName : "(sem nome)") << "\n";
  text << cuedeck::u8s(u8"Caminho: ") << (snap.projectPath.isNotEmpty() ? snap.projectPath : "(sem ficheiro)") << "\n";
  text << "Modo: " << (snap.sessionMode.isNotEmpty() ? snap.sessionMode : "?") << "\n";
  text << cuedeck::u8s(u8"Por guardar: ") << (snap.projectDirty ? cuedeck::u8s(u8"sim") : cuedeck::u8s(u8"não")) << "\n";
  text << "PANIC: " << (snap.panicked ? cuedeck::u8s(u8"sim") : cuedeck::u8s(u8"não")) << "\n";
  text << "Cues: " << snap.cueCount << "\n";
  text << "Snapshots: " << snap.snapshotCount << "\n";
  if (! snap.snapshotNames.isEmpty())
  {
    text << cuedeck::u8s(u8"Nomes: ") << snap.snapshotNames.joinIntoString(", ") << "\n";
  }
  text << cuedeck::u8s(u8"\n## Áudio\n\n");
  text << "- Sample rate: " << snap.sampleRate << "\n";
  text << "- Buffer: " << snap.bufferSize << "\n";
  text << cuedeck::u8s(u8"- Vozes activas / tecto: ") << snap.activeVoices << " / " << snap.maxVoices << "\n";
  text << cuedeck::u8s(u8"- PA aberto: ") << (snap.primaryOpen ? cuedeck::u8s(u8"sim") : cuedeck::u8s(u8"não")) << "\n";
  text << "- PA: " << snap.deviceStatus << "\n";
  text << cuedeck::u8s(u8"- Secundária: ") << snap.secondaryStatus << "\n";
  text << "- ASRC overflow (frames): " << snap.secondaryOverflowFrames << "\n";
  text << "- ASRC underflow (blocos): " << snap.secondaryUnderflowBlocks << "\n\n";
  text << "## MIDI / Sync\n\n";
  text << "- IN: " << snap.midiInputStatus << "\n";
  text << "- OUT: " << snap.midiOutputStatus << "\n";
  text << "- Clock: " << snap.midiClockStatus << "\n";
  text << "- MTC: " << snap.mtcStatus << "\n";
  text << "- MSC: " << snap.mscStatus << "\n";
  text << cuedeck::u8s(u8"- TC: ") << snap.timecodeFps << cuedeck::u8s(u8" fps · ")
       << (snap.timecodeLocked
             ? cuedeck::u8s(u8"LOCK (frame LTC fixture — sem HW)")
             : cuedeck::u8s(u8"TC interno · sem lock HW")) << "\n";
  text << "- VST3: " << (snap.vstProbeStatus.isNotEmpty()
                           ? snap.vstProbeStatus
                           : cuedeck::u8s(u8"(sem probe)")) << "\n";
  text << cuedeck::u8s(u8"- Perda de relógio: ") << (snap.clockLossStatus.isNotEmpty()
                                        ? snap.clockLossStatus
                                        : cuedeck::u8s(u8"(nenhuma)")) << "\n\n";
  text << "## Preflight\n\n";
  if (snap.preflightLines.isEmpty())
    text << "- (vazio)\n";
  else
    for (const auto& line : snap.preflightLines)
      text << "- " << line << "\n";
  text << "\n## Mapa MIDI\n\n";
  if (snap.midiMapLines.isEmpty())
    text << cuedeck::u8s(u8"- (sem ligações)\n");
  else
    for (const auto& line : snap.midiMapLines)
      text << "- " << line << "\n";
  text << "\n## Notas\n\n";
  text << cuedeck::u8s(u8"- Sem telemetria. Ficheiro só local.\n");
  text << cuedeck::u8s(u8"- Não é certificação de hardware.\n");

  if (! outFile.replaceWithText(text))
  {
    error = cuedeck::u8s(u8"Não foi possível escrever o diagnóstico.");
    return false;
  }
  return true;
}
}

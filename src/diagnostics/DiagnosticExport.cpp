#include "diagnostics/DiagnosticExport.h"
#include "app/Utf8.h"

namespace cuedeck::diagnostics
{
bool writeDiagnosticReport(const juce::File& outFile,
                           const DiagnosticSnapshot& snap,
                           juce::String& error)
{
  juce::String text;
  text << "# CueDeck — diagnóstico local\n\n";
  text << "Gerado: " << juce::Time::getCurrentTime().toString(true, true, true, true) << "\n";
  text << "Versão: " << snap.appVersion << "\n";
  text << "SO: " << snap.osName << "\n";
  text << cuedeck::u8s(u8"Projecto: ") << (snap.projectName.isNotEmpty() ? snap.projectName : "(sem nome)") << "\n";
  text << cuedeck::u8s(u8"Caminho: ") << (snap.projectPath.isNotEmpty() ? snap.projectPath : "(sem ficheiro)") << "\n";
  text << "Modo: " << (snap.sessionMode.isNotEmpty() ? snap.sessionMode : "?") << "\n";
  text << cuedeck::u8s(u8"Por guardar: ") << (snap.projectDirty ? "sim" : "não") << "\n";
  text << "PANIC: " << (snap.panicked ? "sim" : "não") << "\n";
  text << "Cues: " << snap.cueCount << "\n";
  text << "Snapshots: " << snap.snapshotCount << "\n";
  if (! snap.snapshotNames.isEmpty())
  {
    text << cuedeck::u8s(u8"Nomes: ") << snap.snapshotNames.joinIntoString(", ") << "\n";
  }
  text << "\n## Áudio\n\n";
  text << "- Sample rate: " << snap.sampleRate << "\n";
  text << "- Buffer: " << snap.bufferSize << "\n";
  text << "- Vozes activas / tecto: " << snap.activeVoices << " / " << snap.maxVoices << "\n";
  text << "- PA aberto: " << (snap.primaryOpen ? "sim" : "não") << "\n";
  text << "- PA: " << snap.deviceStatus << "\n";
  text << "- Secundária: " << snap.secondaryStatus << "\n";
  text << "- ASRC overflow (frames): " << snap.secondaryOverflowFrames << "\n";
  text << "- ASRC underflow (blocos): " << snap.secondaryUnderflowBlocks << "\n\n";
  text << "## MIDI / Sync\n\n";
  text << "- IN: " << snap.midiInputStatus << "\n";
  text << "- OUT: " << snap.midiOutputStatus << "\n";
  text << "- Clock: " << snap.midiClockStatus << "\n";
  text << "- MTC: " << snap.mtcStatus << "\n";
  text << "- MSC: " << snap.mscStatus << "\n";
  text << "- TC: " << snap.timecodeFps << " fps · "
       << (snap.timecodeLocked
             ? cuedeck::u8s(u8"LOCK (frame LTC fixture — sem HW)")
             : cuedeck::u8s(u8"TC interno · sem lock HW")) << "\n";
  text << "- VST3: " << (snap.vstProbeStatus.isNotEmpty()
                           ? snap.vstProbeStatus
                           : cuedeck::u8s(u8"(sem probe)")) << "\n";
  text << "- Perda de relógio: " << (snap.clockLossStatus.isNotEmpty()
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
  text << "- Sem telemetria. Ficheiro só local.\n";
  text << "- Não é certificação de hardware.\n";

  if (! outFile.replaceWithText(text))
  {
    error = cuedeck::u8s(u8"Não foi possível escrever o diagnóstico.");
    return false;
  }
  return true;
}
}

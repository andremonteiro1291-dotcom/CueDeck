#pragma once

#include <juce_core/juce_core.h>

namespace cuedeck::diagnostics
{
/** Relatório local de diagnóstico. Sem telemetria.
 *  Destino habitual: Documents\CueDeck (AppPaths::documentsRoot()). */
struct DiagnosticSnapshot
{
  /** Preencher com UpdateService::currentVersion() — sem hardcode. */
  juce::String appVersion;
  juce::String osName;
  juce::String projectName;
  juce::String projectPath;
  juce::String sessionMode;
  int cueCount = 0;
  int snapshotCount = 0;
  int activeVoices = 0;
  juce::StringArray snapshotNames;
  juce::String deviceStatus;
  juce::String secondaryStatus;
  juce::int64 secondaryOverflowFrames = 0;
  juce::int64 secondaryUnderflowBlocks = 0;
  juce::String midiInputStatus;
  juce::String midiOutputStatus;
  juce::String midiClockStatus;
  juce::String mtcStatus;
  juce::String mscStatus;
  juce::String clockLossStatus;
  juce::String vstProbeStatus;
  int timecodeFps = 0;
  bool timecodeLocked = false;
  juce::StringArray preflightLines;
  juce::StringArray midiMapLines;
  int sampleRate = 0;
  int bufferSize = 0;
  int maxVoices = 0;
  bool primaryOpen = false;
  bool projectDirty = false;
  bool panicked = false;
};

bool writeDiagnosticReport(const juce::File& outFile,
                           const DiagnosticSnapshot& snap,
                           juce::String& error);
}

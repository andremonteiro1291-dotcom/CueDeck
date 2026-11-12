#pragma once

#include <string>

namespace cuedeck::plugins
{
enum class Vst3HostState
{
  NotConfigured,
  SdkPresent,
  HostReady
};

struct PluginHostProbeResult
{
  Vst3HostState state = Vst3HostState::NotConfigured;
  std::string detail;
  bool canOpenEditorWindow = false;
  /** Sempre falso até existir processo isolado medido (ADR / M4). */
  bool outOfProcessHosting = false;
};

/**
 * Prova M0: reporta se o host VST3 está configurado.
 * Com CUEDECK_WITH_VST3=0 (defeito), o estado é NotConfigured — honesto, sem UI falsa.
 * Quando o SDK estiver pinado, este probe passa a HostReady e a app pode abrir o editor.
 */
PluginHostProbeResult probeVst3Host();
}

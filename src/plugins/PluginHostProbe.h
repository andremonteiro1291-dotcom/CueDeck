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
  /** True when the host can open an edit-controller view (IPlugView). */
  bool canOpenEditorWindow = false;
  /** Always false until measured out-of-process hosting exists (ADR / M4). */
  bool outOfProcessHosting = false;
};

/**
 * M0 probe: reports whether this build is configured as a VST3 host
 * (IComponent / IAudioProcessor / IEditController via JUCE).
 * With CUEDECK_WITH_VST3=0, state is NotConfigured — honest, no fake UI.
 * When the SDK is pinned, state becomes HostReady and the host may open the edit controller.
 */
PluginHostProbeResult probeVst3Host();
}

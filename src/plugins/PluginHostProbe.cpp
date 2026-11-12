#include "plugins/PluginHostProbe.h"

#ifndef JUCE_PLUGINHOST_VST3
#define JUCE_PLUGINHOST_VST3 0
#endif

namespace cuedeck::plugins
{
PluginHostProbeResult probeVst3Host()
{
  PluginHostProbeResult r;
#if JUCE_PLUGINHOST_VST3
  r.state = Vst3HostState::HostReady;
  r.detail = "JUCE_PLUGINHOST_VST3=1 (SDK VST3 embutido no JUCE 9). Host em processo — sem isolamento.";
  r.canOpenEditorWindow = true;
  r.outOfProcessHosting = false;
#elif defined(CUEDECK_WITH_VST3) && CUEDECK_WITH_VST3
  r.state = Vst3HostState::SdkPresent;
  r.detail = reinterpret_cast<const char*>(u8"SDK presente; host ainda não activado. Sem isolamento fora de processo.");
  r.canOpenEditorWindow = false;
  r.outOfProcessHosting = false;
#else
  r.state = Vst3HostState::NotConfigured;
  r.detail = "Host VST3 desactivado neste alvo de teste. Sem isolamento fora de processo.";
  r.canOpenEditorWindow = false;
  r.outOfProcessHosting = false;
#endif
  return r;
}
}

#include "plugins/PluginHostProbe.h"

namespace cuedeck::plugins
{
PluginHostProbeResult probeVst3Host()
{
  PluginHostProbeResult r;
#if defined(CUEDECK_WITH_VST3) && CUEDECK_WITH_VST3
  r.state = Vst3HostState::SdkPresent;
  r.detail = "VST3 SDK ligado; host mínimo a validar com plugin de teste.";
  r.canOpenEditorWindow = true;
#else
  r.state = Vst3HostState::NotConfigured;
  r.detail = "VST3 SDK não pinado neste build (CUEDECK_WITH_VST3=0). "
             "Prova de janela VST3 bloqueada até integração do SDK Steinberg.";
  r.canOpenEditorWindow = false;
#endif
  return r;
}
}

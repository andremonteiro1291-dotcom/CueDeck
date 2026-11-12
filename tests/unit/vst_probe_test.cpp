#include "plugins/PluginHostProbe.h"

#include <cstdlib>
#include <iostream>

int main()
{
  const auto r = cuedeck::plugins::probeVst3Host();
  if (r.state != cuedeck::plugins::Vst3HostState::NotConfigured)
  {
    std::cerr << "Build de teste espera NotConfigured sem SDK\n";
    return EXIT_FAILURE;
  }
  if (r.canOpenEditorWindow)
  {
    std::cerr << "Não deve reportar janela VST sem SDK\n";
    return EXIT_FAILURE;
  }
  if (r.detail.empty())
  {
    std::cerr << "Detail vazio\n";
    return EXIT_FAILURE;
  }
  if (r.outOfProcessHosting)
  {
    std::cerr << "Não deve afirmar host fora de processo\n";
    return EXIT_FAILURE;
  }

  std::cout << "vst3_probe_honest_ok: " << r.detail << "\n";
  return EXIT_SUCCESS;
}

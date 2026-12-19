#include "audio/AudioPrefetchService.h"
#include "persistence/ProjectStore.h"

#include <chrono>
#include <iostream>
#include <thread>

int main()
{
  using namespace cuedeck::audio;
  using namespace cuedeck::persistence;

  // Sem media → Unavailable imediato.
  {
    AudioPrefetchService svc;
    CueDefinition c;
    c.id = "a";
    c.type = "Audio";
    c.enabled = true;
    c.mediaPath = {};
    std::vector<CueDefinition> cues { c };
    svc.updateStandby(cues, 0, {});
    const auto e = svc.statusFor("a");
    if (e.state != PrefetchState::Unavailable)
    {
      std::cerr << "expected_unavailable\n";
      return 1;
    }
    // Ready não aparece no hint de UI.
    if (svc.statusStringFor("a").isEmpty())
    {
      std::cerr << "unavailable_should_have_hint\n";
      return 1;
    }
  }

  // Ficheiro em falta → Unavailable.
  {
    AudioPrefetchService svc;
    CueDefinition c;
    c.id = "b";
    c.type = "Audio";
    c.enabled = true;
    c.mediaPath = "Z:/definitely/missing/cuedeck_prefetch_test.wav";
    svc.updateStandby({ c }, 0, {});
    const auto e = svc.statusFor("b");
    if (e.state != PrefetchState::Unavailable)
    {
      std::cerr << "expected_missing_unavailable\n";
      return 1;
    }
  }

  // Mesma chave de schedule: re-chamadas não podem deixar o estado a oscilar
  // (regressão: timer ~15 Hz cancelava o job → «A preparar» eterno).
  {
    AudioPrefetchService svc;
    CueDefinition c;
    c.id = "c";
    c.type = "Audio";
    c.enabled = true;
    c.mediaPath = "Z:/definitely/missing/cuedeck_prefetch_stable.wav";
    c.startSec = 1.5;
    std::vector<CueDefinition> cues { c };
    svc.updateStandby(cues, 0, {});
    const auto first = svc.statusFor("c");
    for (int i = 0; i < 30; ++i)
      svc.updateStandby(cues, 0, {});
    const auto again = svc.statusFor("c");
    if (again.state != first.state || again.detail != first.detail)
    {
      std::cerr << "schedule_key_unstable\n";
      return 1;
    }
  }

  // Ready → statusString vazio (UI mostra só «Preparada · GO»).
  // Sem ficheiro real não chegamos a Ready aqui; o contrato está no serviço.

  std::cout << "audio_prefetch_test OK\n";
  return 0;
}

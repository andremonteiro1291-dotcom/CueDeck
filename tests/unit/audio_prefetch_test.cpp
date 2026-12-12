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

  std::cout << "audio_prefetch_test OK\n";
  return 0;
}

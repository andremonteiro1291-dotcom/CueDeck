#include "media/ClipRegion.h"

#include <cmath>
#include <iostream>

int main()
{
  using cuedeck::media::ClipRegion;
  using cuedeck::media::samplesFromSeconds;
  using cuedeck::media::secondsFromSamples;

  if (samplesFromSeconds(1.0, 48000.0) != 48000)
  {
    std::cerr << "samplesFromSeconds 1s@48k falhou\n";
    return 1;
  }
  if (samplesFromSeconds(-1.0, 48000.0) != 0 || samplesFromSeconds(1.0, 0.0) != 0)
  {
    std::cerr << "samplesFromSeconds guarda falhou\n";
    return 1;
  }
  if (std::abs(secondsFromSamples(24000, 48000.0) - 0.5) > 1.0e-9)
  {
    std::cerr << "secondsFromSamples falhou\n";
    return 1;
  }

  ClipRegion clip;
  clip.assetPath = "assets/demo/abertura.wav";
  clip.startSample = 48000;
  clip.lengthSamples = 96000;
  if (clip.displayName() != "abertura.wav")
  {
    std::cerr << "displayName falhou: " << clip.displayName() << "\n";
    return 1;
  }
  if (std::abs(clip.startSec(48000.0) - 1.0) > 1.0e-9
      || std::abs(clip.lengthSec(48000.0) - 2.0) > 1.0e-9
      || std::abs(clip.endSec(48000.0) - 3.0) > 1.0e-9)
  {
    std::cerr << "ClipRegion tempos falharam\n";
    return 1;
  }

  ClipRegion empty;
  if (empty.displayName().isNotEmpty())
  {
    std::cerr << "displayName vazio falhou\n";
    return 1;
  }

  std::cout << "clip_region_ok\n";
  return 0;
}

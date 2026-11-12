#include <iostream>

// Espelha o tecto documentado em AudioEngine.h. Este teste não abre dispositivo
// e não mede o tempo do callback. 128 vozes só entram no relatório depois de
// um perfil medido no PC e no driver nomeados.
#ifndef CUEDECK_MAX_VOICES
#define CUEDECK_MAX_VOICES 16
#endif

int main()
{
  constexpr int maxVoices = CUEDECK_MAX_VOICES;
  if (maxVoices < 1 || maxVoices > 128)
  {
    std::cerr << "CUEDECK_MAX_VOICES fora de 1..128: " << maxVoices << "\n";
    return 1;
  }

  if (maxVoices != 16)
  {
    std::cerr << "Tecto de vozes inesperado: " << maxVoices
              << " (esperado 16 até haver perfil medido; ver docs/research/praticas-escala-vozes.md)\n";
    return 1;
  }

  std::cout << "voice_pool_limit_ok maxVoices=" << maxVoices
            << " (não é perfil de carga em dispositivo)\n";
  return 0;
}

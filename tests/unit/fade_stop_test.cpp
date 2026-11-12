#include <cmath>
#include <cstdlib>
#include <iostream>

/** Valida a matemática do fade-out usada pelo motor (passo por amostra). */
int main()
{
  const int sampleRate = 48000;
  const int fadeMs = 100;
  const float samples = (float) sampleRate * ((float) fadeMs / 1000.0f);
  const float step = -1.0f / samples;

  float gain = 1.0f;
  int n = 0;
  while (gain > 0.0f && n < sampleRate)
  {
    gain += step;
    ++n;
  }

  if (n < 4700 || n > 4900)
  {
    std::cerr << "Duração de fade inesperada: " << n << " amostras\n";
    return EXIT_FAILURE;
  }

  std::cout << "fade_stop_ok samples=" << n << "\n";
  return EXIT_SUCCESS;
}

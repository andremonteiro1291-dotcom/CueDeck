#include "remote/QrCode.h"

#include <iostream>

int main()
{
  const auto matrix = cuedeck::remote::encodeMatrix("http://127.0.0.1:8765");
  if (matrix.empty())
  {
    std::cerr << "encodeMatrix devolveu matriz vazia\n";
    return 1;
  }
  if (matrix.size < 21)
  {
    std::cerr << "matriz demasiado pequena: " << matrix.size << "\n";
    return 1;
  }
  if ((int) matrix.modules.size() != matrix.size * matrix.size)
  {
    std::cerr << "tamanho de modules inconsistente\n";
    return 1;
  }

  int dark = 0;
  for (auto bit : matrix.modules)
    dark += bit ? 1 : 0;
  if (dark < 10)
  {
    std::cerr << "matriz sem módulos escuros suficientes\n";
    return 1;
  }

  const auto image = cuedeck::remote::encodeImage("http://192.168.0.10:8765", 4, 2);
  if (! image.isValid() || image.getWidth() < 21 || image.getHeight() < 21)
  {
    std::cerr << "encodeImage falhou\n";
    return 1;
  }

  std::cout << "qr_code_ok size=" << matrix.size << " dark=" << dark << "\n";
  return 0;
}

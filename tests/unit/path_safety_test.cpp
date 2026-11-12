#include "media/PathSafety.h"

#include <iostream>

int main()
{
  using cuedeck::media::isSafeFileName;
  using cuedeck::media::isSafeRelativeMediaPath;
  using cuedeck::media::sanitizeFileName;

  if (isSafeRelativeMediaPath("assets/demo/a.wav") == false
      || isSafeRelativeMediaPath("../etc/passwd")
      || isSafeRelativeMediaPath("assets/../../secret")
      || isSafeRelativeMediaPath("C:/Windows/a.wav")
      || isSafeRelativeMediaPath("/abs/a.wav")
      || isSafeRelativeMediaPath({})
      || isSafeRelativeMediaPath("assets/demo/")
      || isSafeRelativeMediaPath("assets\\..\\secret.wav"))
  {
    std::cerr << "isSafeRelativeMediaPath falhou\n";
    return 1;
  }

  if (isSafeFileName("ok.wav") == false
      || isSafeFileName("../x.wav")
      || isSafeFileName("a/b.wav")
      || isSafeFileName({})
      || isSafeFileName(".")
      || isSafeFileName(".."))
  {
    std::cerr << "isSafeFileName falhou\n";
    return 1;
  }

  const auto cleaned = sanitizeFileName("..\\evil.wav");
  if (cleaned.contains("..") || cleaned.contains("\\") || cleaned.contains("/"))
  {
    std::cerr << "sanitizeFileName ainda tem traversal\n";
    return 1;
  }

  std::cout << "path_safety_ok\n";
  return 0;
}

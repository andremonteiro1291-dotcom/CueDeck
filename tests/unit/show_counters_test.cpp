#include "ui/ShowCounters.h"

#include <iostream>

int main()
{
  using namespace cuedeck::ui;
  // Décimos obrigatórios quando ≠ 0 (TimeFormat / IN-OUT); inteiros sem sufixo.
  if (formatShowClock(84.4) != "1:24.4")
  {
    std::cerr << "format_failed " << formatShowClock(84.4) << "\n";
    return 1;
  }
  if (formatShowClock(84.0) != "1:24")
  {
    std::cerr << "format_failed_whole " << formatShowClock(84.0) << "\n";
    return 1;
  }
  ShowWarnThresholds t;
  if (remainingWarnLevel(4.0, 120.0, t) != RemainingWarnLevel::Warn5)
    return 1;
  if (remainingWarnLevel(9.0, 120.0, t) != RemainingWarnLevel::Warn10)
    return 1;
  if (remainingWarnLevel(25.0, 120.0, t) != RemainingWarnLevel::Warn30)
    return 1;
  // Clip curto de 4 s: não arma aviso de 5 s.
  if (remainingWarnLevel(3.0, 4.0, t) != RemainingWarnLevel::None)
    return 1;
  std::cout << "show_counters_test OK\n";
  return 0;
}

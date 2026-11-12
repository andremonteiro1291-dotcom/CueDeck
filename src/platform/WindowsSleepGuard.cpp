#include "platform/WindowsSleepGuard.h"

#include <juce_core/juce_core.h>

#if JUCE_WINDOWS
  #include <windows.h>
#endif

namespace cuedeck::platform
{
void WindowsSleepGuard::setShowActive(bool next) noexcept
{
  if (next == active)
    return;
  active = next;

#if JUCE_WINDOWS
  if (active)
  {
    // Continuar a executar + manter ecrã; só enquanto Espetáculo.
    ::SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);
  }
  else
  {
    ::SetThreadExecutionState(ES_CONTINUOUS);
  }
#endif
}
}

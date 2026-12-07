#include "app/SessionLock.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"

namespace cuedeck::app
{
SessionLock::SessionLock()
{
  // Lock local à máquina (não faz sentido em Roaming entre PCs).
  file = AppPaths::localRoot().getChildFile("session.lock");
  previousCrash = file.existsAsFile();
  file.replaceWithText("CueDeck session active\n"
                       + juce::Time::getCurrentTime().toString(true, true, true, true)
                       + "\n");
}

SessionLock::~SessionLock()
{
  if (! cleared)
    clearCleanly();
}

void SessionLock::clearCleanly()
{
  file.deleteFile();
  cleared = true;
}
}

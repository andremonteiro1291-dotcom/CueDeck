#include "app/SessionLock.h"
#include "app/Utf8.h"

namespace cuedeck::app
{
SessionLock::SessionLock()
{
  file = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
           .getChildFile("CueDeck")
           .getChildFile("session.lock");
  file.getParentDirectory().createDirectory();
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

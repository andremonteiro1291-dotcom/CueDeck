#include "app/AppPaths.h"

namespace cuedeck::app
{
juce::File AppPaths::ensureDirectory(const juce::File& dir)
{
  dir.createDirectory();
  return dir;
}

juce::File AppPaths::installRoot()
{
  return juce::File::getSpecialLocation(juce::File::currentExecutableFile)
    .getParentDirectory();
}

juce::File AppPaths::roamingRoot()
{
  return ensureDirectory(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                           .getChildFile("CueDeck"));
}

juce::File AppPaths::localRoot()
{
#if JUCE_WINDOWS
  return ensureDirectory(juce::File::getSpecialLocation(juce::File::windowsLocalAppData)
                           .getChildFile("CueDeck"));
#else
  // macOS/Linux: Application Support / .local partilhado com roaming para esta fase.
  return roamingRoot();
#endif
}

juce::File AppPaths::documentsRoot()
{
  return ensureDirectory(juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                           .getChildFile("CueDeck"));
}

juce::File AppPaths::crashesDirectory()
{
  return ensureDirectory(localRoot().getChildFile("crashes"));
}

juce::File AppPaths::logsDirectory()
{
  return ensureDirectory(localRoot().getChildFile("logs"));
}

juce::File AppPaths::tempDirectory()
{
  return ensureDirectory(localRoot().getChildFile("temp"));
}

juce::File AppPaths::cacheDirectory()
{
  return ensureDirectory(localRoot().getChildFile("cache"));
}
}

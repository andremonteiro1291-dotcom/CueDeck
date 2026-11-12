#include "persistence/RecentProjectsStore.h"
#include "app/Utf8.h"

#include <algorithm>

namespace cuedeck::persistence
{
juce::File RecentProjectsStore::preferencesFile() const
{
  return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
    .getChildFile("CueDeck")
    .getChildFile("recent-projects.json");
}

void RecentProjectsStore::load()
{
  paths.clear();
  const auto file = preferencesFile();
  if (! file.existsAsFile())
    return;

  const auto parsed = juce::JSON::parse(file);
  const juce::var recent = parsed.isObject() ? parsed["recent"] : parsed;
  if (auto* arr = recent.getArray())
  {
    for (const auto& item : *arr)
    {
      const auto p = item.toString();
      if (p.isNotEmpty())
        paths.push_back(juce::File(p));
      if ((int) paths.size() >= kMaxEntries)
        break;
    }
  }
}

void RecentProjectsStore::save() const
{
  juce::Array<juce::var> arr;
  for (const auto& f : paths)
    arr.add(f.getFullPathName());

  auto* root = new juce::DynamicObject();
  root->setProperty("schemaVersion", 1);
  root->setProperty("recent", juce::var(arr));

  const auto file = preferencesFile();
  file.getParentDirectory().createDirectory();
  file.replaceWithText(juce::JSON::toString(juce::var(root), true));
}

void RecentProjectsStore::touch(const juce::File& projectFile)
{
  if (projectFile.getFullPathName().isEmpty())
    return;

  const auto absolute = projectFile.getFullPathName();
  paths.erase(std::remove_if(paths.begin(), paths.end(),
                              [&](const juce::File& f) { return f.getFullPathName() == absolute; }),
              paths.end());
  paths.insert(paths.begin(), projectFile);
  if ((int) paths.size() > kMaxEntries)
    paths.resize((size_t) kMaxEntries);
  save();
}

void RecentProjectsStore::clear()
{
  paths.clear();
  save();
}
}

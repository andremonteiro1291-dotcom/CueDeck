#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

#include <optional>
#include <vector>

namespace cuedeck::persistence
{
struct BusSend
{
  juce::String busId;
  double gainDb = 0.0;
};

struct CueDefinition
{
  juce::String id;
  juce::String number;
  juce::String name;
  juce::String type { "Audio" };
  juce::String mediaPath;
  std::vector<BusSend> busSends;
};

struct BusDefinition
{
  juce::String id;
  juce::String name;
  juce::String role;
  double gainDb = 0.0;
  bool muted = false;
};

struct RoutingEntry
{
  juce::String busId;
  juce::String deviceEndpointId;
  std::vector<int> channels;
};

struct Project
{
  int schemaVersion = 1;
  juce::String id;
  juce::String name;
  int sampleRate = 48000;
  std::vector<CueDefinition> cues;
  std::vector<BusDefinition> buses;
  std::vector<RoutingEntry> routing;
};

class ProjectStore
{
public:
  static Project makeDemoProject();

  void setProject(Project project);
  const Project& getProject() const noexcept { return project; }
  bool isDirty() const noexcept { return dirty; }

  bool saveToFile(const juce::File& file, juce::String& error);
  bool loadFromFile(const juce::File& file, juce::String& error);

  juce::var toVar() const;
  bool fromVar(const juce::var& root, juce::String& error);

private:
  Project project;
  bool dirty = false;
};
}

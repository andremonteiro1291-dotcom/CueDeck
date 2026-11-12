#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::persistence
{
/** Lista de projectos recentes na máquina (não vai no JSON do espectáculo). */
class RecentProjectsStore
{
public:
  static constexpr int kMaxEntries = 8;

  void load();
  void save() const;
  void touch(const juce::File& projectFile);
  /** Esvazia a lista e grava preferências. */
  void clear();
  const std::vector<juce::File>& entries() const noexcept { return paths; }
  juce::File preferencesFile() const;

private:
  std::vector<juce::File> paths;
};
}

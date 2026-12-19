#include "failover/ProjectRevisionJournal.h"

namespace cuedeck::failover
{
void ProjectRevisionJournal::clear()
{
  entries_.clear();
  currentRev_ = 0;
  consistencyRev_ = 0;
}

void ProjectRevisionJournal::markConsistencyPoint()
{
  consistencyRev_ = currentRev_;
}

std::uint64_t ProjectRevisionJournal::append(const juce::String& kind, const juce::String& cueId,
                                            const juce::var& payload)
{
  ProjectMutation m;
  m.revision = ++currentRev_;
  m.kind = kind;
  m.cueId = cueId;
  m.payload = payload;
  m.unixMs = juce::Time::currentTimeMillis();
  entries_.push_back(std::move(m));
  return currentRev_;
}

std::vector<ProjectMutation> ProjectRevisionJournal::deltasAfter(std::uint64_t afterRevision) const
{
  std::vector<ProjectMutation> out;
  out.reserve(entries_.size());
  for (const auto& e : entries_)
  {
    if (e.revision > afterRevision)
      out.push_back(e);
  }
  return out;
}
}

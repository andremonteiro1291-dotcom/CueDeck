#pragma once

#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

#include <cstdint>
#include <vector>

namespace cuedeck::failover
{
/** Mutação aceite do modelo (ainda sem Guardar no disco do principal). */
struct ProjectMutation
{
  std::uint64_t revision = 0;
  juce::String kind;   // ex.: "cue.rename", "cue.reorder", "undo"
  juce::String cueId;  // opcional
  juce::var payload;
  std::int64_t unixMs = 0;
};

/**
 * Diário ordenado por revisão (P0 esqueleto; P2 completa inventário/media).
 * Fornece ponto de consistência R mesmo com projecto nunca guardado.
 */
class ProjectRevisionJournal
{
public:
  void clear();

  /** Marca snapshot de consistência na revisão actual (ou 0 se vazio). */
  void markConsistencyPoint();
  std::uint64_t consistencyRevision() const noexcept { return consistencyRev_; }

  std::uint64_t currentRevision() const noexcept { return currentRev_; }
  std::size_t size() const noexcept { return entries_.size(); }

  /** Regista mutação; devolve a nova revisão (R+1). */
  std::uint64_t append(const juce::String& kind, const juce::String& cueId, const juce::var& payload);

  /** Deltas estritamente após `afterRevision` (para aplicar em B durante cópia inicial). */
  std::vector<ProjectMutation> deltasAfter(std::uint64_t afterRevision) const;

  bool empty() const noexcept { return entries_.empty(); }

private:
  std::vector<ProjectMutation> entries_;
  std::uint64_t currentRev_ { 0 };
  std::uint64_t consistencyRev_ { 0 };
};
}

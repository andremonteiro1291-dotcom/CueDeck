#pragma once

#include "persistence/ProjectStore.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace cuedeck::cues
{
struct PlayRequest
{
  juce::String cueId;
  juce::String label;
  juce::String mediaPath;
  juce::String busId;
  double gainDb = 0.0;
  double fadeSec = 0.0;
  double startSec = 0.0;
  double endSec = 0.0;
  double fadeInSec = 0.0;
  bool loop = false;
  juce::String transition { "Manual" };
  std::uint64_t generation = 0;
};

class CueScheduler
{
public:
  void setCues(std::vector<cuedeck::persistence::CueDefinition> cues);
  void selectByIndex(int index);
  void selectById(const juce::String& cueId);

  const cuedeck::persistence::CueDefinition* selectedCue() const;
  int selectedIndex() const noexcept { return selection; }

  int standbyIndex() const noexcept { return standby; }
  const cuedeck::persistence::CueDefinition* standbyCue() const;

  /** Move a standby sem tocar e sem alterar a selecção. Índice inválido é ignorado. */
  void armStandby(int index);
  /** Desloca a standby por delta sem wrap nos extremos e sem áudio; salta cues desactivadas. */
  void nudgeStandby(int delta);
  /** Arma a primeira cue cujo `number` coincide exactamente. Devolve false se não existir. */
  bool armStandbyByNumber(const juce::String& cueNumber);
  /** Arma a cue pelo id. Devolve false se não existir. */
  bool armStandbyById(const juce::String& cueId);

  /** Próxima cue activa após `from` (−1 se não existir). */
  int nextEligibleStandby(int from) const;
  /** Cue activa anterior a `from` (−1 se não existir). */
  int previousEligibleStandby(int from) const;
  /** Se a standby actual estiver desactivada, avança para a próxima activa. */
  bool ensureStandbyEligible();

  /** GO: dispara a cue em standby e avança a standby para a seguinte activa.
      Não altera a selecção. `transition` na cue é modo de ENTRADA (GO/Continue/Follow/TIME);
      Continue/Follow/TIME da *próxima* resolvem-se no CommandDispatcher.
      Audio sem mediaPath / Group ou Playlist sem filhos: não avança.
      Wait com durationSec < 0: não avança. */
  std::optional<PlayRequest> go();

  /** Select nunca reproduz. */
  bool lastActionWasPlay() const noexcept { return lastWasPlay; }

  void invalidateGenerations();
  std::uint64_t currentGeneration() const noexcept { return generation; }

  int cueCount() const noexcept { return (int) cues.size(); }

private:
  void advanceStandby();
  bool cueEligible(int index) const noexcept;

  std::vector<cuedeck::persistence::CueDefinition> cues;
  /** −1 = nenhuma; nunca indexar cues vazias com 0 por omissão. */
  int selection = -1;
  int standby = -1;
  std::uint64_t generation = 1;
  bool lastWasPlay = false;
};
}

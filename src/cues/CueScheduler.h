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

  /** GO: dispara a cue em standby. Não altera a selecção.
      Cues com enabled=false são saltadas (avança para a próxima activa).
      Audio sem mediaPath: não avança. Group ou Playlist sem filhos: não avança.
      Playlist com filhos avança uma vez, como Manual.
      Group Manual ou AutoContinue com filhos avança uma vez.
      Group AutoFollow não avança: o último filho, ao acabar sozinho, arma a seguinte.
      Marker/Note avançam já. Wait com durationSec < 0 não avança.
      Wait Manual/AutoContinue avançam; Wait AutoFollow espera o motor.
      Manual e AutoContinue de áudio avançam uma cue.
      AutoFollow de áudio não avança: o fim da cue no motor arma a seguinte. */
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
  int selection = 0;
  int standby = 0;
  std::uint64_t generation = 1;
  bool lastWasPlay = false;
};
}

#pragma once

#include "media/ClipRegion.h"

#include <vector>

namespace cuedeck::media
{
/** Metadados de pista da timeline (não destrutiva). */
struct EditTrack
{
  juce::String id;
  juce::String name;
  juce::String routeLabel;
  juce::String accentHex { "39BFD0" };
  bool muted { false };
  float level { 0.75f };
};

/**
 * Documento de edição não destrutivo: lista de clips + pistas.
 * Os ficheiros originais não são alterados; só decisões de edição.
 */
class EditDocument
{
public:
  static EditDocument makeDemo();

  int sampleRate() const noexcept { return sampleRateHz; }
  void setSampleRate(int hz) noexcept;

  /** Duração visível da sequência (fim do último clip + margem). */
  double durationSec() const noexcept;

  const std::vector<EditTrack>& getTracks() const noexcept { return tracks; }
  const std::vector<ClipRegion>& getClips() const noexcept { return clips; }

  std::vector<ClipRegion> clipsForTrack(const juce::String& trackId) const;
  const ClipRegion* findClip(const juce::String& clipId) const noexcept;
  const EditTrack* findTrack(const juce::String& trackId) const noexcept;

  void setTracks(std::vector<EditTrack> next);
  void setClips(std::vector<ClipRegion> next);

  /** ripple ou overwrite. overwrite não empurra os clips seguintes nem escreve no WAV. */
  juce::String editMode() const noexcept { return mode; }
  void setEditMode(const juce::String& next);

  /** Parte o clip em atSec na timeline. Só metadados; o WAV fica intacto. */
  bool splitClip(const juce::String& clipId, double atSec);
  /** Remove o clip e fecha o buraco na mesma pista. */
  bool rippleDelete(const juce::String& clipId);
  /** Move e redimensiona só este clip. Os vizinhos não se deslocam. */
  bool trimClip(const juce::String& clipId, double newStartSec, double newLengthSec);

  juce::var toVar() const;
  bool applyVar(const juce::var& editor);

private:
  int sampleRateHz { 48000 };
  juce::String mode { "overwrite" };
  std::vector<EditTrack> tracks;
  std::vector<ClipRegion> clips;
};
}

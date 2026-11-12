#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>
#include <vector>

// Playlist no CueScheduler, sem AudioEngine.
// Playlist sem childCueIds: go() não devolve pedido e a standby fica.
// Playlist com filhos: go() devolve a cue (transição Manual) e avança uma posição.
// A verificação de ficheiros dos filhos fica no CommandDispatcher.

namespace
{
int fail(const char* message)
{
  std::cerr << message << '\n';
  return 1;
}

cuedeck::persistence::CueDefinition makeCue(const char* id,
                                            const char* number,
                                            const char* name,
                                            const juce::String& mediaPath)
{
  cuedeck::persistence::CueDefinition cue;
  cue.id = id;
  cue.number = number;
  cue.name = name;
  cue.type = "Audio";
  cue.mediaPath = mediaPath;
  cue.transition = "Manual";
  cue.busSends.push_back({ "bus.pa", 0.0 });
  return cue;
}
}

int main()
{
  auto emptyPlaylist = makeCue("playlist-empty", "P0", "Lista vazia", {});
  emptyPlaylist.type = "Playlist";
  auto afterEmpty = makeCue("after-empty", "01", "Depois da vazia", "assets/demo/a.wav");

  cuedeck::cues::CueScheduler emptyScheduler;
  emptyScheduler.setCues({ emptyPlaylist, afterEmpty });
  emptyScheduler.selectByIndex(1);
  emptyScheduler.armStandby(0);
  const int standbyBeforeEmpty = emptyScheduler.standbyIndex();
  auto emptyGo = emptyScheduler.go();
  if (emptyGo.has_value())
    return fail("Playlist vazia não deve devolver PlayRequest");
  if (emptyScheduler.standbyIndex() != standbyBeforeEmpty)
    return fail("Playlist vazia não deve avançar a standby");
  if (emptyScheduler.selectedIndex() != 1)
    return fail("Playlist vazia não deve alterar a selecção");
  if (emptyScheduler.lastActionWasPlay())
    return fail("Playlist vazia não deve marcar play");

  auto childA = makeCue("track-a", "P1", "Faixa A", "assets/demo/faixa_a.wav");
  auto childB = makeCue("track-b", "P2", "Faixa B", "assets/demo/faixa_b.wav");
  if (childA.mediaPath.isEmpty() || childB.mediaPath.isEmpty())
    return fail("Os filhos Audio da playlist devem ter mediaPath");

  auto playlist = makeCue("playlist-ready", "P", "Lista", {});
  playlist.type = "Playlist";
  playlist.childCueIds = { childA.id, childB.id };
  auto afterPlaylist = makeCue("after-playlist", "02", "Depois da lista", "assets/demo/depois.wav");

  cuedeck::cues::CueScheduler readyScheduler;
  readyScheduler.setCues({ playlist, afterPlaylist, childA, childB });
  readyScheduler.selectByIndex(2);
  readyScheduler.armStandby(0);
  auto readyGo = readyScheduler.go();
  if (! readyGo.has_value() || readyGo->cueId != "playlist-ready" || readyGo->transition != "Manual")
    return fail("Playlist com filhos deveria devolver a lista em Manual");
  if (readyScheduler.standbyIndex() != 1 || readyScheduler.standbyCue() == nullptr
      || readyScheduler.standbyCue()->id != "after-playlist")
    return fail("Playlist com filhos deveria avançar a standby para depois da lista");
  if (readyScheduler.selectedIndex() != 2)
    return fail("Playlist go() não deve alterar a selecção");
  if (! readyScheduler.lastActionWasPlay())
    return fail("Playlist com filhos deveria marcar play");

  std::cout << "scheduler_playlist_ok\n";
  return 0;
}

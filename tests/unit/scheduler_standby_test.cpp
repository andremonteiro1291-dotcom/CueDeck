#include "cues/CueScheduler.h"
#include "persistence/ProjectStore.h"

#include <iostream>
#include <vector>

// Prova a separação entre selecção (inspector) e standby (alvo do GO).
//
// API em cuedeck::cues::CueScheduler:
//   int standbyIndex() const noexcept;
//   void armStandby(int index);
//   void selectByIndex(int index);
//   std::optional<PlayRequest> go();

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
  std::vector<cuedeck::persistence::CueDefinition> cues;
  cues.push_back(makeCue("cue-01", "01", "Com ficheiro A", "assets/demo/a.wav"));
  cues.push_back(makeCue("cue-02", "02", "Com ficheiro B", "assets/demo/b.wav"));
  cues.push_back(makeCue("cue-03", "03", "Sem ficheiro", {}));

  cuedeck::cues::CueScheduler scheduler;
  scheduler.setCues(cues);

  // selectByIndex não altera a standby, mesmo quando a selecção muda.
  const int standbyAtLoad = scheduler.standbyIndex();
  scheduler.selectByIndex(0);
  if (scheduler.standbyIndex() != standbyAtLoad || scheduler.selectedIndex() != 0)
    return fail("selectByIndex(0) não deve alterar standbyIndex");

  scheduler.selectByIndex(1);
  if (scheduler.standbyIndex() != standbyAtLoad)
    return fail("selectByIndex não deve alterar standbyIndex");
  if (scheduler.selectedIndex() != 1)
    return fail("selectByIndex deveria actualizar a selecção");
  if (scheduler.lastActionWasPlay())
    return fail("selectByIndex não deve marcar play");

  // A selecção fica na cue sem ficheiro; a standby é armada noutra cue.
  scheduler.selectByIndex(2);
  if (scheduler.standbyIndex() != standbyAtLoad)
    return fail("selectByIndex(2) não deve alterar standbyIndex");

  const int armTarget = standbyAtLoad == 0 ? 1 : 0;
  scheduler.armStandby(armTarget);
  if (scheduler.standbyIndex() != armTarget || scheduler.standbyIndex() == standbyAtLoad)
    return fail("armStandby deveria mudar standbyIndex");
  if (scheduler.selectedIndex() != 2)
    return fail("armStandby não deve alterar a selecção");
  if (scheduler.lastActionWasPlay())
    return fail("armStandby não deve marcar play");

  // mediaPath vazio, antes de qualquer play: não há pedido e a standby fica.
  scheduler.armStandby(2);
  if (scheduler.standbyIndex() != 2)
    return fail("armStandby deveria apontar a standby para a cue sem ficheiro");
  auto denied = scheduler.go();
  if (denied.has_value() || scheduler.lastActionWasPlay())
    return fail("mediaPath vazio não deve produzir play");
  if (scheduler.standbyIndex() != 2)
    return fail("mediaPath vazio não deve avançar a standby");
  if (scheduler.selectedIndex() != 2)
    return fail("go() recusado não deve alterar a selecção");

  scheduler.armStandby(armTarget);
  if (scheduler.standbyIndex() != armTarget)
    return fail("armStandby deveria repor a standby na cue com ficheiro");

  // GO reproduz a standby, não a linha seleccionada, e avança só a standby.
  const auto armedId = armTarget == 0 ? juce::String("cue-01") : juce::String("cue-02");
  const auto armedPath = armTarget == 0 ? juce::String("assets/demo/a.wav")
                                         : juce::String("assets/demo/b.wav");
  auto played = scheduler.go();
  if (! played.has_value() || played->cueId != armedId || played->mediaPath != armedPath)
    return fail("go() deveria reproduzir a standby, não a selecção");
  if (played->cueId == "cue-03")
    return fail("go() não deve reproduzir a cue seleccionada");
  if (! scheduler.lastActionWasPlay())
    return fail("go() com mediaPath deveria marcar play");
  if (scheduler.selectedIndex() != 2)
    return fail("go() não deve alterar a selecção");
  if (scheduler.standbyIndex() != armTarget + 1)
    return fail("go() válido com transição Manual deveria avançar a standby");

  // Depois de um GO válido, um mediaPath vazio continua a não avançar.
  scheduler.armStandby(2);
  const bool playFlagAfterValidGo = scheduler.lastActionWasPlay();
  auto deniedAgain = scheduler.go();
  if (deniedAgain.has_value())
    return fail("mediaPath vazio não deve produzir play");
  if (scheduler.standbyIndex() != 2)
    return fail("mediaPath vazio não deve avançar a standby");
  if (scheduler.selectedIndex() != 2)
    return fail("go() recusado não deve alterar a selecção");
  if (scheduler.lastActionWasPlay() != playFlagAfterValidGo)
    return fail("go() recusado não deve reescrever lastActionWasPlay");

  // Audio com mediaPath vazio: sem pedido e a standby fica.
  {
    auto emptyAudio = makeCue("cue-audio-empty", "04", "Audio sem ficheiro", {});
    emptyAudio.type = "Audio";
    auto following = makeCue("cue-04b", "05", "Cue seguinte", "assets/demo/c.wav");

    std::vector<cuedeck::persistence::CueDefinition> audioCues;
    audioCues.push_back(emptyAudio);
    audioCues.push_back(following);

    cuedeck::cues::CueScheduler audioScheduler;
    audioScheduler.setCues(audioCues);
    audioScheduler.selectByIndex(1);
    audioScheduler.armStandby(0);
    const int standbyBeforeEmptyAudio = audioScheduler.standbyIndex();
    auto emptyAudioGo = audioScheduler.go();
    if (emptyAudioGo.has_value())
      return fail("Audio com mediaPath vazio não deve devolver PlayRequest");
    if (audioScheduler.standbyIndex() != standbyBeforeEmptyAudio)
      return fail("Audio com mediaPath vazio não deve avançar a standby");
    if (audioScheduler.selectedIndex() != 1)
      return fail("Audio com mediaPath vazio não deve alterar a selecção");
  }

  // Marker e Wait correm sem média: go() devolve pedido e avança a standby.
  {
    auto marker = makeCue("cue-marker", "M1", "Marcador", {});
    marker.type = "Marker";
    auto wait = makeCue("cue-wait", "W1", "Espera", {});
    wait.type = "Wait";
    auto after = makeCue("cue-after-nomedia", "A1", "Depois", "assets/demo/d.wav");

    std::vector<cuedeck::persistence::CueDefinition> noMedia;
    noMedia.push_back(marker);
    noMedia.push_back(wait);
    noMedia.push_back(after);

    cuedeck::cues::CueScheduler noMediaScheduler;
    noMediaScheduler.setCues(noMedia);
    noMediaScheduler.selectByIndex(2);

    noMediaScheduler.armStandby(0);
    auto markerGo = noMediaScheduler.go();
    if (! markerGo.has_value() || markerGo->cueId != "cue-marker" || ! markerGo->mediaPath.isEmpty())
      return fail("Marker com mediaPath vazio deveria devolver pedido sem média");
    if (noMediaScheduler.standbyIndex() != 1)
      return fail("Marker com mediaPath vazio deveria avançar a standby");
    if (noMediaScheduler.selectedIndex() != 2)
      return fail("Marker go() não deve alterar a selecção");

    noMediaScheduler.armStandby(1);
    auto waitGo = noMediaScheduler.go();
    if (! waitGo.has_value() || waitGo->cueId != "cue-wait" || ! waitGo->mediaPath.isEmpty())
      return fail("Wait com mediaPath vazio deveria devolver pedido sem média");
    if (noMediaScheduler.standbyIndex() != 2)
      return fail("Wait com mediaPath vazio deveria avançar a standby");
    if (noMediaScheduler.selectedIndex() != 2)
      return fail("Wait go() não deve alterar a selecção");
  }

  {
    cuedeck::cues::CueScheduler editing;
    editing.setCues(cues);
    editing.selectByIndex(2);
    editing.armStandby(1);
    auto reordered = cues;
    std::swap(reordered[0], reordered[2]);
    reordered[0].name = "Renamed cue";
    editing.setCues(reordered);
    if (editing.selectedCue()->id != cues[2].id || editing.standbyCue()->id != cues[1].id)
      return fail("Editing/reordering must preserve selection and standby IDs");
  }

  std::cout << "scheduler_standby_ok\n";
  return 0;
}

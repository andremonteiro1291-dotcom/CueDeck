#include "media/MediaRelinker.h"
#include "persistence/ProjectStore.h"

#include <iostream>

int main()
{
  auto project = cuedeck::persistence::ProjectStore::makeDemoProject();
  // Forçar um caminho em falta com o nome de um WAV demo existente.
  for (auto& cue : project.cues)
  {
    if (! cue.type.equalsIgnoreCase("Audio"))
      continue;
    cue.mediaPath = "assets/demo/missing_renamed_sine.wav";
    break;
  }

  // Sem search root com o ficheiro: stillMissing.
  auto r1 = cuedeck::media::relinkMissingAudioByFileName(project, {});
  if (r1.relinked != 0)
  {
    std::cerr << "não deveria religar sem roots\n";
    return 1;
  }

  // Criar ficheiro temporário com o nome pedido e religar.
  const auto tmpRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("cuedeck_relink_test");
  tmpRoot.deleteRecursively();
  tmpRoot.createDirectory();
  const auto fake = tmpRoot.getChildFile("missing_renamed_sine.wav");
  fake.replaceWithText("RIFF"); // conteúdo irrelevante para o religar por nome

  auto r2 = cuedeck::media::relinkMissingAudioByFileName(project, { tmpRoot });
  if (r2.relinked < 1)
  {
    std::cerr << "relink por nome falhou\n";
    for (const auto& n : r2.notes)
      std::cerr << n << "\n";
    return 1;
  }

  fake.deleteFile();
  tmpRoot.deleteRecursively();
  std::cout << "media_relinker_ok\n";
  return 0;
}

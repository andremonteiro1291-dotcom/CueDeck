#include "persistence/RecentProjectsStore.h"

#include <iostream>

int main()
{
  cuedeck::persistence::RecentProjectsStore store;
  // Usar pasta temp para não poluir as preferências reais: touch + save no path de teste
  // via override não existe — validamos só a API touch/ordem em memória após load vazio.
  const auto a = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("cuedeck_recent_a.json");
  const auto b = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("cuedeck_recent_b.json");
  a.replaceWithText("{}");
  b.replaceWithText("{}");

  store.touch(a);
  store.touch(b);
  store.touch(a);

  if (store.entries().size() < 2)
  {
    std::cerr << "recent entries em falta\n";
    return 1;
  }
  if (store.entries().front().getFullPathName() != a.getFullPathName())
  {
    std::cerr << "touch não promoveu ao topo\n";
    return 1;
  }

  a.deleteFile();
  b.deleteFile();
  // Limpar preferências escritas por este teste
  store.preferencesFile().deleteFile();

  std::cout << "recent_projects_ok\n";
  return 0;
}

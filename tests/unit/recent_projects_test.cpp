#include "persistence/RecentProjectsStore.h"

#include <iostream>
#include <vector>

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

  // Caminho vazio: no-op (não inventa entradas).
  const auto beforeEmpty = store.entries().size();
  store.touch(juce::File());
  if (store.entries().size() != beforeEmpty)
  {
    std::cerr << "touch vazio alterou a lista\n";
    return 1;
  }

  // Tecto kMaxEntries: o mais antigo cai; o último touch fica no topo.
  std::vector<juce::File> overflow;
  for (int i = 0; i < cuedeck::persistence::RecentProjectsStore::kMaxEntries + 2; ++i)
  {
    auto f = juce::File::getSpecialLocation(juce::File::tempDirectory)
               .getChildFile("cuedeck_recent_overflow_" + juce::String(i) + ".json");
    f.replaceWithText("{}");
    overflow.push_back(f);
    store.touch(f);
  }
  if ((int) store.entries().size() != cuedeck::persistence::RecentProjectsStore::kMaxEntries)
  {
    std::cerr << "kMaxEntries não aplicado\n";
    return 1;
  }
  if (store.entries().front().getFullPathName() != overflow.back().getFullPathName())
  {
    std::cerr << "overflow não promoveu o último touch\n";
    return 1;
  }

  store.clear();
  if (! store.entries().empty())
  {
    std::cerr << "clear não esvaziou a lista\n";
    return 1;
  }

  a.deleteFile();
  b.deleteFile();
  for (auto& f : overflow)
    f.deleteFile();
  // Limpar preferências escritas por este teste
  store.preferencesFile().deleteFile();

  std::cout << "recent_projects_ok\n";
  return 0;
}

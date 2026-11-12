#include "media/EditDocument.h"

#include <iostream>

int main()
{
  auto doc = cuedeck::media::EditDocument::makeDemo();
  if (doc.getClips().empty() || doc.getTracks().empty())
  {
    std::cerr << "demo EditDocument vazio\n";
    return 1;
  }

  const auto firstId = doc.getClips().front().id;
  const auto before = doc.getClips().size();
  if (! doc.splitClip(firstId, doc.getClips().front().startSec((double) doc.sampleRate()) + 0.5))
  {
    std::cerr << "splitClip falhou\n";
    return 1;
  }
  if (doc.getClips().size() != before + 1)
  {
    std::cerr << "splitClip não criou segundo clip\n";
    return 1;
  }

  const auto round = doc.toVar();
  cuedeck::media::EditDocument again;
  if (! again.applyVar(round) || again.getClips().size() != doc.getClips().size())
  {
    std::cerr << "EditDocument roundtrip falhou\n";
    return 1;
  }

  std::cout << "edit_document_ok\n";
  return 0;
}

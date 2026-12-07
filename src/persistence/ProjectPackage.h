#pragma once

#include "persistence/ProjectStore.h"

#include <juce_core/juce_core.h>

#include <vector>

namespace cuedeck::persistence
{
/** Referência a media de áudio usada por cues (e pads, se fornecidos). */
struct PackagedMediaRef
{
  juce::String sourcePathStored; // valor actual em mediaPath
  juce::File sourceFile;         // resolvido no disco (pode não existir)
  juce::String cueOrPadLabel;    // para mensagens
};

struct PackageResult
{
  juce::File projectFile;
  juce::File packageFolder;
  int copiedFiles = 0;
  int skippedMissing = 0;
  juce::StringArray notes;
};

struct MissingMediaEntry
{
  juce::String ownerKind; // "cue" | "pad"
  juce::String ownerId;   // cue id ou número de pad
  juce::String label;
  juce::String storedPath;
};

/**
 * Pacote de projecto estilo Reaper/Ableton Collect:
 * pasta com .cuedeck + media/ e caminhos relativos.
 * Ver docs/instalacao-estrutura.md.
 */
struct ProjectPackage
{
  static constexpr const char* kProjectExtension = ".cuedeck";
  static constexpr const char* kMediaFolderName = "media";

  /** Garante extensão .cuedeck (não altera .json legados se já a tiverem). */
  static juce::File withProjectExtension(juce::File file);

  /** Lista ficheiros de áudio referenciados pelas cues Audio. */
  static std::vector<PackagedMediaRef> collectAudioRefs(const Project& project,
                                                        const juce::File& projectDir);

  /** Ficheiros referenciados que não existem no disco. */
  static std::vector<MissingMediaEntry> listMissingAudio(const Project& project,
                                                         const juce::File& projectDir);

  /**
   * Guarda só o ficheiro de projecto (sem copiar media).
   * Caminhos mantêm-se como estão (absolutos ou relativos).
   */
  static bool saveProjectOnly(ProjectStore& store,
                              const juce::File& projectFile,
                              juce::String& error);

  /**
   * Cria pasta do pacote: <nome>/<nome>.cuedeck + media/*.
   * Actualiza mediaPath das cues Audio para media/<ficheiro>.
   * packageRootOrFile: pasta destino ou ficheiro .cuedeck (usa o pai).
   */
  static bool saveProjectWithLibrary(ProjectStore& store,
                                     const juce::File& packageRootOrFile,
                                     PackageResult& result,
                                     juce::String& error);

  /**
   * Como saveProjectWithLibrary, depois compacta a pasta num .zip ao lado.
   * A pasta solta permanece; o zip é cópia de transporte.
   */
  static bool saveProjectWithLibraryZip(ProjectStore& store,
                                        const juce::File& packageRootOrFile,
                                        PackageResult& result,
                                        juce::File& zipFile,
                                        juce::String& error);

  /** Substitui o mediaPath de uma cue Audio pelo ficheiro escolhido (absoluto). */
  static bool replaceCueMediaPath(Project& project,
                                  const juce::String& cueId,
                                  const juce::File& replacement,
                                  juce::String& error);
};
}

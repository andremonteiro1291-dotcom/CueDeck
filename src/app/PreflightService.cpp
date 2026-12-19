#include "app/PreflightService.h"
#include "app/AppPaths.h"
#include "app/Utf8.h"
#include "control/MidiSendParser.h"
#include "media/MediaLibrary.h"
#include "media/PathSafety.h"

#if JUCE_WINDOWS
 #include <windows.h>
#endif

namespace cuedeck::app
{
namespace
{
juce::File recordingsDirectory()
{
  return AppPaths::ensureDirectory(AppPaths::documentsRoot().getChildFile("Recordings"));
}

bool directoryAcceptsWrite(const juce::File& dir)
{
  if (dir.existsAsFile())
    return false;
  if (dir.isDirectory())
    return dir.hasWriteAccess();

  auto parent = dir.getParentDirectory();
  while (parent != dir)
  {
    if (parent.existsAsFile())
      return false;
    if (parent.isDirectory())
      return parent.hasWriteAccess();
    const auto next = parent.getParentDirectory();
    if (next == parent)
      return false;
    parent = next;
  }
  return false;
}

bool secondaryStatusNames(const juce::String& status, const juce::String& deviceName)
{
  return deviceName.isNotEmpty() && status.startsWith(deviceName + " @ ");
}

void addItem(std::vector<PreflightItem>& items,
             PreflightSeverity severity,
             const char* code,
             const juce::String& message,
             const juce::String& cueId = {})
{
  PreflightItem item;
  item.severity = severity;
  item.code = code;
  item.message = message;
  item.cueId = cueId;
  items.push_back(std::move(item));
}
}

std::vector<PreflightItem> PreflightService::evaluate(const cuedeck::persistence::Project& project,
                                                      const cuedeck::audio::AudioEngine& engine,
                                                      const juce::String& midiInputStatus,
                                                      bool midiOutputOpen) const
{
  const auto t0 = juce::Time::getMillisecondCounterHiRes();
  std::vector<PreflightItem> items;
  auto mark = [t0](const char* step)
  {
    const auto ms = juce::Time::getMillisecondCounterHiRes() - t0;
    DBG("CueDeck Preflight [" << step << "] +" << juce::String(ms, 1) << " ms");
  };
  mark("start");

  if (project.name.trim().isEmpty())
  {
    addItem(items, PreflightSeverity::Warn, "project.empty-name",
            cuedeck::u8s(u8"O projecto não tem nome. Defina-o em Configurações → Geral."));
  }

  {
    int emptyNames = 0;
    juce::String firstId;
    for (const auto& cue : project.cues)
    {
      if (cue.name.trim().isEmpty())
      {
        ++emptyNames;
        if (firstId.isEmpty())
          firstId = cue.id;
      }
    }
    if (emptyNames > 0)
    {
      addItem(items, PreflightSeverity::Warn, "cue.empty-name",
              cuedeck::u8s(u8"Há ") + juce::String(emptyNames)
                + cuedeck::u8s(u8" cue(s) sem nome. Dificulta o GO e a folha de cues."),
              firstId);
    }
  }

  if (engine.isPanicked())
  {
    addItem(items, PreflightSeverity::Block, "panic.rearm",
            cuedeck::u8s(u8"Motor em PANIC; rearme necessário. O GO não dispara."));
  }

  const int masterIndex = engine.masterSlotIndex();
  if (! engine.isSlotOpen(masterIndex))
  {
    addItem(items, PreflightSeverity::Block, "device.master-down",
            engine.slotStatus(masterIndex).isNotEmpty()
              ? engine.slotStatus(masterIndex)
              : cuedeck::u8s(u8"Master clock sem dispositivo aberto. Sem fallback. Reabra em Definições."));
  }
  else
  {
    const auto masterStatus = engine.slotStatus(masterIndex);
    if (masterStatus.containsIgnoreCase(cuedeck::u8s(u8"falha"))
        || masterStatus.containsIgnoreCase(cuedeck::u8s(u8"silêncio"))
        || masterStatus.containsIgnoreCase(cuedeck::u8s(u8"perdido")))
    {
      addItem(items, PreflightSeverity::Block, "device.master-down", masterStatus);
    }
  }

  {
    int masters = 0;
    juce::StringArray slotNames;
    for (int i = 0; i < (int) project.deviceSlots.size(); ++i)
    {
      const auto& slot = project.deviceSlots[(size_t) i];
      if (slot.isMasterClock)
        ++masters;
      if (slot.enabled && slot.deviceName.isNotEmpty())
      {
        if (slotNames.contains(slot.deviceName))
          addItem(items, PreflightSeverity::Block, "device.slot-duplicate",
                  cuedeck::u8s(u8"Dois slots usam «") + slot.deviceName
                    + cuedeck::u8s(u8"». Sem fallback."));
        else
          slotNames.add(slot.deviceName);
      }
      if (slot.enabled && slot.deviceName.isNotEmpty() && i != masterIndex && ! engine.isSlotOpen(i))
        addItem(items, PreflightSeverity::Block, "device.slot-down",
                cuedeck::u8s(u8"Slot ") + juce::String(i) + cuedeck::u8s(u8" («")
                  + slot.deviceName + cuedeck::u8s(u8"») fechado ou em falha. Sem fallback."));
    }
    if (masters != 1)
      addItem(items, PreflightSeverity::Block, "device.master-count",
              cuedeck::u8s(u8"É necessário exactamente um master clock (encontrados ")
                + juce::String(masters) + ").");
  }

  juce::StringArray preferredLabels;
  for (const auto& entry : project.routing)
  {
    const auto resolved = cuedeck::persistence::migrateEndpointId(entry.deviceEndpointId, masterIndex);
    if (! resolved.startsWith("dev.slot.")) continue;
    const auto label = entry.deviceLabel.trim();
    if (label.isNotEmpty() && ! preferredLabels.contains(label))
      preferredLabels.add(label);
  }

  if (! preferredLabels.isEmpty())
  {
    // A enumeração só refresca nomes. Não abre o dispositivo nem troca o que está a tocar.
    const auto names = const_cast<cuedeck::audio::AudioEngine&>(engine).getAvailableDeviceNames();
    if (names.isEmpty())
    {
      addItem(items, PreflightSeverity::Warn, "device.list-empty",
              cuedeck::u8s(u8"O routing tem nomes de dispositivo e a lista enumerada está vazia. Não se escolhe outro."));
    }
    else
    {
      for (const auto& label : preferredLabels)
      {
        if (names.contains(label))
          continue;

        juce::String buses;
        for (const auto& entry : project.routing)
        {
          if (entry.deviceLabel.trim() != label)
            continue;
          if (buses.isNotEmpty())
            buses << ", ";
          buses << (entry.busId.isNotEmpty() ? entry.busId : "?");
        }

        addItem(items, PreflightSeverity::Block, "device.missing",
                cuedeck::u8s(u8"Dispositivo «") + label + cuedeck::u8s(u8"» em falta (")
                  + buses + cuedeck::u8s(u8"). Esse lado fica em silêncio."));
      }
    }
  }

  for (const auto& route : project.routing)
  {
    const auto resolved = cuedeck::persistence::migrateEndpointId(route.deviceEndpointId, masterIndex);
    if (! resolved.startsWith("dev.slot.")) continue;
    const int slotIndex = resolved.fromFirstOccurrenceOf("dev.slot.", false, false).getIntValue();
    if (slotIndex == masterIndex) continue;
    if (! engine.isSlotOpen(slotIndex)
        || ! secondaryStatusNames(engine.slotStatus(slotIndex), route.deviceLabel))
      addItem(items, PreflightSeverity::Block, "device.satellite-mismatch",
              cuedeck::u8s(u8"Satélite indisponível (slot ") + juce::String(slotIndex)
                + "): " + route.deviceLabel);
  }
  for (const auto& cue : project.cues)
    if (cue.type.equalsIgnoreCase("Timecode"))
      addItem(items, PreflightSeverity::Block, "timecode.disabled",
              cuedeck::u8s(u8"LTC / MTC desativados. Esta cue não será executada."), cue.id);

  bool anySatelliteOpen = false;
  for (int i = 0; i < cuedeck::persistence::kMaxDeviceSlots; ++i)
    if (i != masterIndex && engine.isSlotOpen(i))
      anySatelliteOpen = true;
  if (anySatelliteOpen)
  {
    addItem(items, PreflightSeverity::Warn, "device.clocks-independent",
            cuedeck::u8s(u8"Relógios independentes; fase entre master e satélites não garantida. "
                         u8"LTC/MTC não sincronizam osciladores."));
  }

  if (engine.hasSecondaryOpen()
      && (engine.secondaryOverflowFrames() > 0 || engine.secondaryUnderflowBlocks() > 0))
  {
    addItem(items, PreflightSeverity::Warn, "device.asrc-xrun",
            cuedeck::u8s(u8"A ponte master→satélite já contou overflow=")
              + juce::String((juce::int64) engine.secondaryOverflowFrames())
              + cuedeck::u8s(u8" e underflowblocos=")
              + juce::String((juce::int64) engine.secondaryUnderflowBlocks())
              + cuedeck::u8s(u8". ASRC linear ainda limitado."));
  }

  const auto recordings = recordingsDirectory();
  if (! directoryAcceptsWrite(recordings))
  {
    addItem(items, PreflightSeverity::Warn, "recording.unwritable",
            cuedeck::u8s(u8"A pasta de gravação não aceita escrita: ") + recordings.getFullPathName()
              + cuedeck::u8s(u8". A toma não fica garantida."));
  }

  if (engine.sampleRate() != project.sampleRate || engine.bufferSize() != project.bufferSize)
  {
    addItem(items, PreflightSeverity::Warn, "engine.format",
            cuedeck::u8s(u8"O dispositivo está em ") + juce::String(engine.sampleRate())
              + cuedeck::u8s(u8" Hz, buffer ") + juce::String(engine.bufferSize())
              + cuedeck::u8s(u8". O projecto pede ") + juce::String(project.sampleRate)
              + cuedeck::u8s(u8" Hz, buffer ") + juce::String(project.bufferSize) + ".");
  }

  if (midiInputStatus.containsIgnoreCase(cuedeck::u8s(u8"nenhum dispositivo"))
      || midiInputStatus.containsIgnoreCase(cuedeck::u8s(u8"não foi possível abrir"))
      || midiInputStatus.containsIgnoreCase(cuedeck::u8s(u8"não está disponível"))
      || midiInputStatus.containsIgnoreCase(cuedeck::u8s(u8"nenhuma entrada")))
  {
    addItem(items, PreflightSeverity::Warn, "midi.input",
            midiInputStatus.isNotEmpty()
              ? midiInputStatus
              : cuedeck::u8s(u8"MIDI: entrada indisponível. O teclado e o rato continuam."));
  }

  int missingMedia = 0;
  int emptyMedia = 0;
  int unsafePaths = 0;
  juce::String firstEmptyMediaId;
  juce::String firstMissingMediaId;
  juce::String firstUnsafeId;
  for (const auto& cue : project.cues)
  {
    const auto type = cue.type.trim();
    if (! type.equalsIgnoreCase("Audio") && ! type.equalsIgnoreCase(cuedeck::u8s(u8"Áudio")))
      continue;
    if (cue.mediaPath.isEmpty())
    {
      ++emptyMedia;
      if (firstEmptyMediaId.isEmpty())
        firstEmptyMediaId = cue.id;
      continue;
    }

    if (! juce::File::isAbsolutePath(cue.mediaPath)
        && ! cuedeck::media::isSafeRelativeMediaPath(cue.mediaPath))
    {
      ++unsafePaths;
      if (firstUnsafeId.isEmpty())
        firstUnsafeId = cue.id;
      continue;
    }

    const auto file = cuedeck::media::MediaLibrary::resolvePath(cue.mediaPath);
    if (! file.existsAsFile())
    {
      ++missingMedia;
      if (firstMissingMediaId.isEmpty())
        firstMissingMediaId = cue.id;
    }
  }

  if (emptyMedia > 0)
  {
    addItem(items, PreflightSeverity::Warn, "media.empty-path",
            cuedeck::u8s(u8"Há ") + juce::String(emptyMedia)
              + cuedeck::u8s(u8" cue(s) de áudio sem mediaPath. O GO dessa cue não toca."),
            firstEmptyMediaId);
  }

  if (unsafePaths > 0)
  {
    addItem(items, PreflightSeverity::Block, "media.unsafe-path",
            cuedeck::u8s(u8"Há ") + juce::String(unsafePaths)
              + cuedeck::u8s(u8" caminho(s) de media rejeitado(s) (path traversal)."),
            firstUnsafeId);
  }
  if (missingMedia > 0)
  {
    addItem(items, PreflightSeverity::Block, "media.missing",
            cuedeck::u8s(u8"Há ") + juce::String(missingMedia)
              + cuedeck::u8s(u8" cue(s) de áudio com ficheiro em falta. Religar media antes do ensaio."),
            firstMissingMediaId);
  }

  int missingSnapshots = 0;
  juce::String firstMissingSnapCueId;
  for (const auto& cue : project.cues)
  {
    const auto type = cue.type.trim();
    if (! type.equalsIgnoreCase("Snapshot")
        && ! type.equalsIgnoreCase("Recall")
        && ! type.equalsIgnoreCase("SnapshotRecall"))
      continue;
    if (cue.mediaPath.isEmpty())
    {
      ++missingSnapshots;
      if (firstMissingSnapCueId.isEmpty())
        firstMissingSnapCueId = cue.id;
      continue;
    }
    bool found = false;
    for (const auto& snap : project.snapshots)
    {
      if (snap.id == cue.mediaPath || snap.name.equalsIgnoreCase(cue.mediaPath))
      {
        found = true;
        break;
      }
    }
    if (! found)
    {
      ++missingSnapshots;
      if (firstMissingSnapCueId.isEmpty())
        firstMissingSnapCueId = cue.id;
    }
  }
  if (missingSnapshots > 0)
  {
    addItem(items, PreflightSeverity::Warn, "snapshot.missing",
            cuedeck::u8s(u8"Há ") + juce::String(missingSnapshots)
              + cuedeck::u8s(u8" cue(s) Snapshot com id/nome em falta. O GO avança sem alterar gains."),
            firstMissingSnapCueId);
  }

  {
    int unusedSnapshots = 0;
    for (const auto& snap : project.snapshots)
    {
      bool used = false;
      for (const auto& cue : project.cues)
      {
        const auto type = cue.type.trim();
        if (! type.equalsIgnoreCase("Snapshot")
            && ! type.equalsIgnoreCase("Recall")
            && ! type.equalsIgnoreCase("SnapshotRecall"))
          continue;
        if (cue.mediaPath == snap.id || cue.mediaPath.equalsIgnoreCase(snap.name))
        {
          used = true;
          break;
        }
      }
      if (! used)
        ++unusedSnapshots;
    }
    if (unusedSnapshots > 0)
    {
      addItem(items, PreflightSeverity::Warn, "snapshot.unused",
              cuedeck::u8s(u8"Há ") + juce::String(unusedSnapshots)
                + cuedeck::u8s(u8" snapshot(s) sem cue Snapshot. Podem ser removidos em Configurações."));
    }
  }

  int emptyContainers = 0;
  for (const auto& cue : project.cues)
  {
    const auto type = cue.type.trim();
    if (! type.equalsIgnoreCase("Group") && ! type.equalsIgnoreCase("Playlist"))
      continue;
    if (cue.childCueIds.empty())
      ++emptyContainers;
  }
  if (emptyContainers > 0)
  {
    addItem(items, PreflightSeverity::Warn, "group.empty",
            cuedeck::u8s(u8"Há ") + juce::String(emptyContainers)
              + cuedeck::u8s(u8" Group/Playlist sem filhos. O GO não avança nessas cues."));
  }

  // Números duplicados: MSC GO por Q_number arma a primeira coincidência.
  juce::StringArray duplicateNums;
  juce::String firstDuplicateCueId;
  {
    juce::StringArray seen;
    juce::StringArray seenIds;
    for (const auto& cue : project.cues)
    {
      const auto num = cue.number.trim();
      if (num.isEmpty())
        continue;
      const int seenIdx = seen.indexOf(num, true);
      if (seenIdx >= 0)
      {
        if (! duplicateNums.contains(num, true))
        {
          duplicateNums.add(num);
          if (firstDuplicateCueId.isEmpty()
              && juce::isPositiveAndBelow(seenIdx, seenIds.size()))
          {
            // Id da *primeira* ocorrência (a que o MSC GO arma).
            firstDuplicateCueId = seenIds[seenIdx];
          }
        }
      }
      else
      {
        seen.add(num);
        seenIds.add(cue.id);
      }
    }
  }
  if (! duplicateNums.isEmpty())
  {
    const auto listed = duplicateNums.joinIntoString(", ");
    addItem(items, PreflightSeverity::Warn, "cue.duplicate-number",
            cuedeck::u8s(u8"Números de cue repetidos: ") + listed
              + cuedeck::u8s(u8". MSC GO arma a primeira coincidência."),
            firstDuplicateCueId);
  }

  {
    int emptyNumbers = 0;
    juce::String firstEmptyNumberId;
    for (const auto& cue : project.cues)
    {
      if (cue.number.trim().isEmpty())
      {
        ++emptyNumbers;
        if (firstEmptyNumberId.isEmpty())
          firstEmptyNumberId = cue.id;
      }
    }
    if (emptyNumbers > 0)
    {
      addItem(items, PreflightSeverity::Warn, "cue.empty-number",
              cuedeck::u8s(u8"Há ") + juce::String(emptyNumbers)
                + cuedeck::u8s(u8" cue(s) sem número. MSC Q_number e a folha TSV ficam ambíguos."),
              firstEmptyNumberId);
    }
  }

  int orphanChildren = 0;
  {
    juce::StringArray ids;
    for (const auto& cue : project.cues)
      ids.add(cue.id);
    for (const auto& cue : project.cues)
    {
      for (const auto& childId : cue.childCueIds)
      {
        if (! ids.contains(childId))
          ++orphanChildren;
      }
    }
  }
  if (orphanChildren > 0)
  {
    addItem(items, PreflightSeverity::Warn, "group.orphan-child",
            cuedeck::u8s(u8"Há ") + juce::String(orphanChildren)
              + cuedeck::u8s(u8" referência(s) a filhos em falta em Group/Playlist."));
  }

  int badMidiSend = 0;
  juce::String firstBadMidiSendId;
  int midiSendCount = 0;
  juce::String firstMidiSendId;
  int badTimecode = 0;
  juce::String firstBadTimecodeId;
  for (const auto& cue : project.cues)
  {
    const auto type = cue.type.trim();
    if (type.equalsIgnoreCase("MidiSend"))
    {
      ++midiSendCount;
      if (firstMidiSendId.isEmpty())
        firstMidiSendId = cue.id;
      if (cue.mediaPath.isEmpty()
          || ! cuedeck::control::parseMidiSendPath(cue.mediaPath).has_value())
      {
        ++badMidiSend;
        if (firstBadMidiSendId.isEmpty())
          firstBadMidiSendId = cue.id;
      }
    }
    else if (type.equalsIgnoreCase("Timecode"))
    {
      // Formato mínimo HH:MM:SS:FF (4 campos numéricos).
      auto parts = juce::StringArray::fromTokens(cue.mediaPath, ":", "");
      parts.removeEmptyStrings();
      if (parts.size() < 4)
      {
        ++badTimecode;
        if (firstBadTimecodeId.isEmpty())
          firstBadTimecodeId = cue.id;
      }
    }
  }
  if (midiSendCount > 0 && ! midiOutputOpen)
  {
    addItem(items, PreflightSeverity::Warn, "midisend.no-output",
            cuedeck::u8s(u8"Há ") + juce::String(midiSendCount)
              + cuedeck::u8s(u8" cue(s) MidiSend sem saída MIDI aberta. O GO avança sem enviar."),
            firstMidiSendId);
  }
  if (badMidiSend > 0)
  {
    addItem(items, PreflightSeverity::Warn, "midisend.invalid",
            cuedeck::u8s(u8"Há ") + juce::String(badMidiSend)
              + cuedeck::u8s(u8" cue(s) MidiSend com mediaPath inválido."),
            firstBadMidiSendId);
  }
  if (badTimecode > 0)
  {
    addItem(items, PreflightSeverity::Warn, "timecode.invalid",
            cuedeck::u8s(u8"Há ") + juce::String(badTimecode)
              + cuedeck::u8s(u8" cue(s) Timecode com mediaPath inválido (use HH:MM:SS:FF)."),
            firstBadTimecodeId);
  }

  int zeroWait = 0;
  juce::String firstZeroWaitId;
  int badFade = 0;
  juce::String firstBadFadeId;
  int zeroFade = 0;
  juce::String firstZeroFadeId;
  for (const auto& cue : project.cues)
  {
    const auto type = cue.type.trim();
    if (type.equalsIgnoreCase("Wait") && cue.durationSec <= 0.0)
    {
      ++zeroWait;
      if (firstZeroWaitId.isEmpty())
        firstZeroWaitId = cue.id;
    }
    if (type.equalsIgnoreCase("Fade"))
    {
      bool hasBus = false;
      for (const auto& send : cue.busSends)
      {
        if (send.busId.trim().isNotEmpty())
        {
          hasBus = true;
          break;
        }
      }
      if (! hasBus)
      {
        ++badFade;
        if (firstBadFadeId.isEmpty())
          firstBadFadeId = cue.id;
        continue;
      }
      const double fade = cue.fadeOutSec > 0.0 ? cue.fadeOutSec : cue.fadeSec;
      if (fade <= 0.0)
      {
        ++zeroFade;
        if (firstZeroFadeId.isEmpty())
          firstZeroFadeId = cue.id;
      }
    }
  }
  if (zeroWait > 0)
  {
    addItem(items, PreflightSeverity::Warn, "wait.zero-duration",
            cuedeck::u8s(u8"Há ") + juce::String(zeroWait)
              + cuedeck::u8s(u8" cue(s) Wait com duração ≤ 0. O autofollow pode avançar imediatamente."),
            firstZeroWaitId);
  }
  if (badFade > 0)
  {
    addItem(items, PreflightSeverity::Warn, "fade.missing-bus",
            cuedeck::u8s(u8"Há ") + juce::String(badFade)
              + cuedeck::u8s(u8" cue(s) Fade sem busSends/busId. O GO avança sem rampa."),
            firstBadFadeId);
  }
  if (zeroFade > 0)
  {
    addItem(items, PreflightSeverity::Warn, "fade.zero-duration",
            cuedeck::u8s(u8"Há ") + juce::String(zeroFade)
              + cuedeck::u8s(u8" cue(s) Fade com duração ≤ 0. A rampa não é audível."),
            firstZeroFadeId);
  }

  int oscSend = 0;
  juce::String firstOscId;
  int stemsGroups = 0;
  juce::String firstStemsId;
  for (const auto& cue : project.cues)
  {
    const auto type = cue.type.trim();
    if (type.equalsIgnoreCase("OscSend"))
    {
      ++oscSend;
      if (firstOscId.isEmpty())
        firstOscId = cue.id;
    }
    if (type.equalsIgnoreCase("Group")
        && cue.groupMode.trim().equalsIgnoreCase("Stems"))
    {
      ++stemsGroups;
      if (firstStemsId.isEmpty())
        firstStemsId = cue.id;
    }
  }
  if (oscSend > 0)
  {
    addItem(items, PreflightSeverity::Warn, "osc.not-implemented",
            cuedeck::u8s(u8"Há ") + juce::String(oscSend)
              + cuedeck::u8s(u8" cue(s) OscSend. OSC não está implementado — o GO avança sem enviar."),
            firstOscId);
  }
  if (stemsGroups > 0)
  {
    addItem(items, PreflightSeverity::Warn, "stems.no-cursor",
            cuedeck::u8s(u8"Há ") + juce::String(stemsGroups)
              + cuedeck::u8s(u8" Group em modo Stems. Sem cursor único no motor — o GO não toca."),
            firstStemsId);
  }

#if JUCE_WINDOWS
  {
    ULARGE_INTEGER freeBytesAvailable {}, totalBytes {}, totalFree {};
    const auto path = recordings.getFullPathName();
    if (recordings.isDirectory()
        && GetDiskFreeSpaceExW(path.toWideCharPointer(), &freeBytesAvailable, &totalBytes, &totalFree))
    {
      const auto freeMb = (juce::int64) (freeBytesAvailable.QuadPart / (1024ull * 1024ull));
      if (freeMb < 200)
      {
        addItem(items, PreflightSeverity::Warn, "recording.low-space",
                cuedeck::u8s(u8"Espaço livre na pasta de gravação ≈ ")
                  + juce::String(freeMb) + cuedeck::u8s(u8" MiB. A toma pode falhar."));
      }
    }
  }
#endif

  mark("done");
  for (const auto& item : items)
  {
    DBG("CueDeck Preflight item ["
        << (item.severity == PreflightSeverity::Block ? "BLOCK" : "WARN")
        << "] " << item.code << cuedeck::u8s(u8" — ") << item.message);
  }
  return items;
}
}

#include "persistence/ProjectStore.h"
#include "persistence/UiWindowStateStore.h"
#include "app/Utf8.h"

#include <algorithm>
#include <cmath>

namespace cuedeck::persistence
{
namespace
{
juce::String newId() { return juce::Uuid().toDashedString(); }

std::vector<DeviceSlotDefinition> makeDefaultDeviceSlots()
{
  std::vector<DeviceSlotDefinition> slots;
  for (int i = 0; i < kMaxDeviceSlots; ++i)
  {
    DeviceSlotDefinition slot;
    slot.id = deviceSlotId(i);
    slot.enabled = (i == 0);
    slot.isMasterClock = (i == 0);
    slot.deviceName.clear();
    slot.openChannelCount = 0;
    slots.push_back(std::move(slot));
  }
  return slots;
}

void ensureDeviceSlots(Project& p)
{
  if (p.deviceSlots.size() == (size_t) kMaxDeviceSlots)
  {
    int masters = 0;
    for (const auto& s : p.deviceSlots)
      if (s.isMasterClock)
        ++masters;
    if (masters == 1)
      return;
  }
  p.deviceSlots = makeDefaultDeviceSlots();
}

void migrateRoutingEndpoints(Project& p)
{
  int masterIndex = 0;
  for (int i = 0; i < (int) p.deviceSlots.size(); ++i)
    if (p.deviceSlots[(size_t) i].isMasterClock)
    {
      masterIndex = i;
      break;
    }
  const int satelliteIndex = masterIndex == 0 ? 1 : 0;
  juce::String masterLabel;
  juce::String satelliteLabel;
  for (const auto& route : p.routing)
  {
    if ((route.deviceEndpointId == "dev.primary" || route.deviceEndpointId == "dev.wasapi.default")
        && masterLabel.isEmpty())
      masterLabel = route.deviceLabel;
    if (route.deviceEndpointId == "dev.secondary" && satelliteLabel.isEmpty())
      satelliteLabel = route.deviceLabel;
  }
  for (auto& route : p.routing)
    route.deviceEndpointId = migrateEndpointId(route.deviceEndpointId, masterIndex);

  if (juce::isPositiveAndBelow(masterIndex, (int) p.deviceSlots.size()) && masterLabel.isNotEmpty()
      && p.deviceSlots[(size_t) masterIndex].deviceName.isEmpty())
  {
    p.deviceSlots[(size_t) masterIndex].deviceName = masterLabel;
    p.deviceSlots[(size_t) masterIndex].enabled = true;
  }
  if (juce::isPositiveAndBelow(satelliteIndex, (int) p.deviceSlots.size()) && satelliteLabel.isNotEmpty()
      && p.deviceSlots[(size_t) satelliteIndex].deviceName.isEmpty())
  {
    p.deviceSlots[(size_t) satelliteIndex].deviceName = satelliteLabel;
    p.deviceSlots[(size_t) satelliteIndex].enabled = true;
  }
}
}

juce::String migrateEndpointId(const juce::String& endpointId, int masterSlotIndex)
{
  const int master = juce::jlimit(0, kMaxDeviceSlots - 1, masterSlotIndex);
  const int satellite = juce::jlimit(0, kMaxDeviceSlots - 1, master == 0 ? 1 : 0);
  if (endpointId == "dev.primary" || endpointId == "dev.wasapi.default" || endpointId.isEmpty())
    return deviceSlotId(master);
  if (endpointId == "dev.secondary")
    return deviceSlotId(satellite);
  if (endpointId.startsWith("dev.slot."))
    return endpointId;
  return deviceSlotId(master);
}

Project ProjectStore::makeBlankProject()
{
  Project p;
  p.schemaVersion = kProjectSchemaCurrent;
  p.id = newId();
  p.name = cuedeck::u8s(u8"Projecto novo");
  p.sampleRate = 48000;
  p.bufferSize = 256;
  p.deviceSlots = makeDefaultDeviceSlots();

  p.buses.push_back({ "bus.pa", "PA", "PA", 0.0, false, false, "WASAPI default", "54C78A" });
  p.buses.push_back({ "bus.palco", "PALCO", "Palco", -3.0, false, false, "WASAPI default", "39BFD0" });
  p.buses.push_back({ "bus.click", "CLICK", "Click", 0.0, false, false, "WASAPI default", "A78BFA" });
  p.buses.push_back({ "bus.broadcast", "BROADCAST", "Broadcast", 0.0, false, false, "WASAPI default", "E6B45D" });
  p.buses.push_back({ "bus.preview", "PREVIEW", "Preview", -6.0, false, false, "Auscultadores", "A9B5C4" });

  const auto masterId = deviceSlotId(0);
  p.routing.push_back({ "bus.pa", masterId, "WASAPI default", { 0, 1 } });
  p.routing.push_back({ "bus.palco", masterId, "WASAPI default", { 0, 1 } });
  p.routing.push_back({ "bus.click", masterId, "WASAPI default", { 0 } });
  p.routing.push_back({ "bus.broadcast", masterId, "WASAPI default", { 0, 1 } });
  p.routing.push_back({ "bus.preview", masterId, "Auscultadores", { 0, 1 } });
  return p;
}

Project ProjectStore::makeDemoProject()
{
  Project p = makeBlankProject();
  p.name = cuedeck::u8s(u8"Espetáculo 01");

  auto addCue = [&](const char* num, const juce::String& name, const char* media,
                    double dur, double gain, double fade, const char* bus = "bus.pa")
  {
    CueDefinition c;
    c.id = newId();
    c.number = num;
    c.name = name;
    c.type = "Audio";
    c.mediaPath = media;
    c.durationSec = dur;
    c.gainDb = gain;
    c.fadeSec = fade;
    c.colourHex = "39BFD0";
    c.busSends.push_back({ bus, gain });
    p.cues.push_back(c);
  };

  // mediaPath distintos sob assets/demo/ (fixtures de Generate-DemoWavs.ps1).
  addCue("01", "Ambiente sala", "assets/demo/ambiente_sala.wav", 8.0, -2.0, 1.0);
  addCue("02", "Abertura musical", "assets/demo/abertura.wav", 6.0, -1.0, 2.0);
  addCue("03", cuedeck::u8s(u8"Voz apresentação"), "assets/demo/voz_apresentacao.wav", 4.0, -3.0, 0.5);
  addCue("04", cuedeck::u8s(u8"Cena 02 — Entrada"), "assets/demo/cena_entrada.wav", 5.0, 0.0, 0.5);
  addCue("05", "Tema principal", "assets/demo/tema_principal.wav", 10.0, 0.0, 2.0);
  addCue("06", cuedeck::u8s(u8"Saída de cena"), "assets/demo/saida_cena.wav", 4.0, -2.0, 1.5);
  addCue("07", "Click guia", "assets/demo/click_guia.wav", 0.08, -6.0, 0.0, "bus.click");
  addCue("08", "Aplauso", "assets/demo/aplauso.wav", 3.5, -1.0, 0.3);
  // Notas de ensaio no demo (não afectam o GO).
  if (p.cues.size() >= 4)
    p.cues[3].notes = cuedeck::u8s(u8"Entrada: confirmar luz 2 e microfone sem fio.");
  if (p.cues.size() >= 5)
    p.cues[4].notes = cuedeck::u8s(u8"Tema longo — não Panic a meio se houver solo ao vivo.");

  SnapshotDefinition snap;
  snap.id = "snap.demo.quiet";
  snap.name = cuedeck::u8s(u8"Demo quieto");
  snap.busGains.push_back({ "bus.pa", -6.0 });
  snap.busGains.push_back({ "bus.click", -12.0 });
  p.snapshots.push_back(snap);

  {
    CueDefinition c;
    c.id = newId();
    c.number = "09";
    c.name = cuedeck::u8s(u8"Recall quieto");
    c.type = "Snapshot";
    c.mediaPath = "snap.demo.quiet";
    c.durationSec = 0.0;
    c.colourHex = "A78BFA";
    p.cues.push_back(c);
  }
  {
    CueDefinition c;
    c.id = newId();
    c.number = "10";
    c.name = cuedeck::u8s(u8"Fade PA −6 dB");
    c.type = "Fade";
    c.gainDb = -6.0;
    c.fadeSec = 1.5;
    c.durationSec = 0.0;
    c.colourHex = "E6B45D";
    c.busSends.push_back({ "bus.pa", -6.0 });
    p.cues.push_back(c);
  }
  {
    CueDefinition c;
    c.id = newId();
    c.number = "11";
    c.name = "MidiSend GO echo";
    c.type = "MidiSend";
    c.mediaPath = "note/36/1/100";
    c.durationSec = 0.0;
    c.colourHex = "54C78A";
    p.cues.push_back(c);
  }
  {
    CueDefinition c;
    c.id = newId();
    c.number = "12";
    c.name = "Timecode 01:00:00:00";
    c.type = "Timecode";
    c.mediaPath = "01:00:00:00";
    c.durationSec = 0.0;
    c.colourHex = "39BFD0";
    p.cues.push_back(c);
  }
  return p;
}

void ProjectStore::setProject(Project next)
{
  project = std::move(next);
  dirty = true;
}

bool ProjectStore::setProjectName(const juce::String& name)
{
  const auto trimmed = name.trim();
  if (trimmed.isEmpty())
    return false;
  project.name = trimmed;
  dirty = true;
  return true;
}

bool ProjectStore::updateCueRegion(const juce::String& cueId,
                                   double startSec,
                                   double endSec,
                                   double fadeInSec,
                                   double fadeOutSec,
                                   bool loop,
                                   const juce::String& transition,
                                   double entryDelaySec)
{
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.startSec = juce::jmax(0.0, startSec);
    c.endSec = juce::jmax(0.0, endSec);
    c.fadeInSec = juce::jmax(0.0, fadeInSec);
    c.fadeOutSec = juce::jmax(0.0, fadeOutSec);
    c.fadeSec = c.fadeOutSec;
    c.loop = loop;
    if (transition.isNotEmpty())
      c.transition = transition;
    c.entryDelaySec = juce::jmax(0.0, entryDelaySec);
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::renameCue(const juce::String& cueId, const juce::String& newName)
{
  if (cueId.isEmpty() || newName.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;

    c.name = newName;
    dirty = true;
    return true;
  }

  return false;
}

bool ProjectStore::updateCueNumber(const juce::String& cueId, const juce::String& newNumber)
{
  const auto trimmed = newNumber.trim();
  if (cueId.isEmpty() || trimmed.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;

    c.number = trimmed;
    dirty = true;
    return true;
  }

  return false;
}

bool ProjectStore::updateCueColour(const juce::String& cueId, const juce::String& colourHex)
{
  auto hex = colourHex.trim().trimCharactersAtStart("#");
  if (cueId.isEmpty() || hex.length() != 6)
    return false;

  for (int i = 0; i < hex.length(); ++i)
  {
    const auto ch = hex[i];
    const bool ok = (ch >= '0' && ch <= '9')
                 || (ch >= 'a' && ch <= 'f')
                 || (ch >= 'A' && ch <= 'F');
    if (! ok)
      return false;
  }
  hex = hex.toUpperCase();

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    if (c.colourHex.equalsIgnoreCase(hex))
      return true;
    c.colourHex = hex;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueNotes(const juce::String& cueId, const juce::String& notes)
{
  if (cueId.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    if (c.notes == notes)
      return true;
    c.notes = notes;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueChildren(const juce::String& groupId,
                                     const std::vector<juce::String>& childIds)
{
  if (groupId.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != groupId)
      continue;
    c.childCueIds = childIds;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueDuration(const juce::String& cueId, double durationSec)
{
  if (cueId.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.durationSec = durationSec;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueMediaPath(const juce::String& cueId, const juce::String& mediaPath)
{
  if (cueId.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.mediaPath = mediaPath.trim();
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueStopPreviousOnGo(const juce::String& cueId, bool stopPreviousOnGo)
{
  if (cueId.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.stopPreviousOnGo = stopPreviousOnGo;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueEnabled(const juce::String& cueId, bool enabled)
{
  if (cueId.isEmpty())
    return false;

  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.enabled = enabled;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueAudioEdit(const juce::String& cueId,
                                      const std::optional<cuedeck::audio::AudioEditDocument>& edit)
{
  if (cueId.isEmpty())
    return false;
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.audioEdit = edit;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueRehearsalMarks(const juce::String& cueId,
                                          const std::vector<RehearsalMark>& marks)
{
  if (cueId.isEmpty())
    return false;
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.rehearsalMarks = marks;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueGainDb(const juce::String& cueId, double gainDb)
{
  if (cueId.isEmpty())
    return false;
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    c.gainDb = gainDb;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::applyCueNormalizeOffset(const juce::String& cueId, double normalizeOffsetDb)
{
  if (cueId.isEmpty() || ! std::isfinite(normalizeOffsetDb))
    return false;
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    // Trim implícito na cue; NÃO alterar busSends (saídas mostram só ganho manual).
    c.normalizeOffsetDb = normalizeOffsetDb;
    c.gainDb = 0.0;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::clearCueNormalizeOffset(const juce::String& cueId)
{
  if (cueId.isEmpty())
    return false;
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    if (std::abs(c.normalizeOffsetDb) < 0.01)
      return true;
    c.normalizeOffsetDb = 0.0;
    dirty = true;
    return true;
  }
  return false;
}

juce::String ProjectStore::captureBusGainsSnapshot(const juce::String& id, const juce::String& name)
{
  if (name.isEmpty())
    return {};

  SnapshotDefinition snap;
  snap.id = id.isNotEmpty() ? id : newId();
  snap.name = name;
  for (const auto& bus : project.buses)
    snap.busGains.push_back({ bus.id, bus.gainDb });

  for (auto& existing : project.snapshots)
  {
    if (existing.id == snap.id)
    {
      existing = snap;
      dirty = true;
      return snap.id;
    }
  }
  project.snapshots.push_back(std::move(snap));
  dirty = true;
  return project.snapshots.back().id;
}

int ProjectStore::pruneOrphanChildren()
{
  juce::StringArray ids;
  for (const auto& cue : project.cues)
    ids.add(cue.id);

  int removed = 0;
  for (auto& cue : project.cues)
  {
    const auto before = cue.childCueIds.size();
    cue.childCueIds.erase(std::remove_if(cue.childCueIds.begin(), cue.childCueIds.end(),
                                         [&](const juce::String& childId)
                                         { return ! ids.contains(childId); }),
                          cue.childCueIds.end());
    removed += (int) (before - cue.childCueIds.size());
  }
  if (removed > 0)
    dirty = true;
  return removed;
}

bool ProjectStore::removeSnapshot(const juce::String& snapshotId)
{
  if (snapshotId.isEmpty())
    return false;

  const auto before = project.snapshots.size();
  project.snapshots.erase(std::remove_if(project.snapshots.begin(), project.snapshots.end(),
                                         [&](const SnapshotDefinition& s) { return s.id == snapshotId; }),
                          project.snapshots.end());
  if (project.snapshots.size() == before)
    return false;

  for (auto& c : project.cues)
  {
    const auto type = c.type.trim();
    if (! type.equalsIgnoreCase("Snapshot")
        && ! type.equalsIgnoreCase("Recall")
        && ! type.equalsIgnoreCase("SnapshotRecall"))
      continue;
    if (c.mediaPath == snapshotId)
      c.mediaPath.clear();
  }
  dirty = true;
  return true;
}

bool ProjectStore::removeCue(const juce::String& cueId)
{
  if (cueId.isEmpty())
    return false;

  const auto before = project.cues.size();
  project.cues.erase(std::remove_if(project.cues.begin(), project.cues.end(),
                                    [&](const CueDefinition& c) { return c.id == cueId; }),
                     project.cues.end());
  if (project.cues.size() == before)
    return false;

  for (auto& c : project.cues)
  {
    c.childCueIds.erase(std::remove(c.childCueIds.begin(), c.childCueIds.end(), cueId),
                        c.childCueIds.end());
  }
  dirty = true;
  return true;
}

juce::String ProjectStore::duplicateCue(const juce::String& cueId)
{
  if (cueId.isEmpty())
    return {};

  int index = -1;
  for (int i = 0; i < (int) project.cues.size(); ++i)
  {
    if (project.cues[(size_t) i].id == cueId)
    {
      index = i;
      break;
    }
  }
  if (index < 0)
    return {};

  CueDefinition copy = project.cues[(size_t) index];
  copy.id = newId();
  copy.number = copy.number + "b";
  copy.name = copy.name + cuedeck::u8s(u8" (cópia)");
  // Filhos do Group/Playlist não se duplicam em cascata nesta fase.
  project.cues.insert(project.cues.begin() + index + 1, std::move(copy));
  dirty = true;
  return project.cues[(size_t) index + 1].id;
}

juce::String ProjectStore::insertBlankAudioCue(int afterIndex)
{
  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  return insertBlankAudioCueAt(insertAt);
}

juce::String ProjectStore::insertBlankAudioCueAt(int insertAt)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Nova cue");
  c.type = "Audio";
  c.durationSec = 0.0;
  c.colourHex = "39BFD0";
  c.busSends.push_back({ "bus.pa", 0.0 });

  insertAt = juce::jlimit(0, (int) project.cues.size(), insertAt);
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertWaitCue(int afterIndex, double durationSec)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Espera");
  c.type = "Wait";
  c.durationSec = juce::jmax(0.0, durationSec);
  c.colourHex = "A9B5C4";
  c.transition = "AutoContinue";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

bool ProjectStore::moveCue(const juce::String& cueId, int delta)
{
  if (cueId.isEmpty() || delta == 0)
    return false;
  int index = -1;
  for (int i = 0; i < (int) project.cues.size(); ++i)
  {
    if (project.cues[(size_t) i].id == cueId)
    {
      index = i;
      break;
    }
  }
  if (index < 0)
    return false;
  const int target = index + delta;
  if (target < 0 || target >= (int) project.cues.size())
    return false;
  std::swap(project.cues[(size_t) index], project.cues[(size_t) target]);
  dirty = true;
  return true;
}

bool ProjectStore::moveCueToIndex(const juce::String& cueId, int newIndex)
{
  if (cueId.isEmpty() || project.cues.empty())
    return false;

  int from = -1;
  for (int i = 0; i < (int) project.cues.size(); ++i)
  {
    if (project.cues[(size_t) i].id == cueId)
    {
      from = i;
      break;
    }
  }
  if (from < 0)
    return false;

  const int n = (int) project.cues.size();
  int to = juce::jlimit(0, n - 1, newIndex);
  if (to == from)
    return false;

  auto cue = std::move(project.cues[(size_t) from]);
  project.cues.erase(project.cues.begin() + from);
  if (to > from)
    --to;
  project.cues.insert(project.cues.begin() + to, std::move(cue));
  dirty = true;
  return true;
}

juce::String ProjectStore::insertMarkerCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Marcador");
  c.type = "Marker";
  c.durationSec = 0.0;
  c.colourHex = "A78BFA";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

bool ProjectStore::cycleCueTransition(const juce::String& cueId)
{
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    const auto t = c.transition.trim();
    if (t.equalsIgnoreCase("Manual") || t.isEmpty() || t.equalsIgnoreCase("GO"))
      c.transition = "AutoContinue";
    else if (t.equalsIgnoreCase("AutoContinue") || t.equalsIgnoreCase("Auto-Continue")
             || t.equalsIgnoreCase("Auto-continua") || t.equalsIgnoreCase("Continue"))
      c.transition = "AutoFollow";
    else if (t.equalsIgnoreCase("AutoFollow") || t.equalsIgnoreCase("Auto-Follow")
             || t.equalsIgnoreCase("Auto-segue") || t.equalsIgnoreCase("Follow"))
      c.transition = "Time";
    else
      c.transition = "Manual";
    dirty = true;
    return true;
  }
  return false;
}

void ProjectStore::renumberCuesSequential()
{
  for (int i = 0; i < (int) project.cues.size(); ++i)
    project.cues[(size_t) i].number = juce::String(i + 1).paddedLeft('0', 2);
  dirty = true;
}

juce::String ProjectStore::insertGroupCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Grupo");
  c.type = "Group";
  c.groupMode = "Parallel";
  c.durationSec = 0.0;
  c.colourHex = "54C78A";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertSnapshotCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Snapshot");
  c.type = "Snapshot";
  c.durationSec = 0.0;
  c.colourHex = "A78BFA";
  c.transition = "Manual";
  if (! project.snapshots.empty())
  {
    c.mediaPath = project.snapshots.back().id;
    if (project.snapshots.back().name.isNotEmpty())
      c.name = cuedeck::u8s(u8"Recall ") + project.snapshots.back().name;
  }

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertFadeCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Fade PA");
  c.type = "Fade";
  c.gainDb = -6.0;
  c.fadeSec = 1.0;
  c.durationSec = 0.0;
  c.colourHex = "E6B45D";
  c.transition = "Manual";
  c.busSends.push_back({ "bus.pa", -6.0 });

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertMidiSendCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = "MidiSend Note 36";
  c.type = "MidiSend";
  c.mediaPath = "note/36/1/100";
  c.durationSec = 0.0;
  c.colourHex = "54C78A";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertTimecodeCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = "Timecode 01:00:00:00";
  c.type = "Timecode";
  c.mediaPath = "01:00:00:00";
  c.durationSec = 0.0;
  c.colourHex = "5B8DEF";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertStopCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Stop All");
  c.type = "Stop";
  c.durationSec = 0.0;
  c.fadeSec = 0.25;
  c.fadeOutSec = 0.25;
  c.colourHex = "E85D5D";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertPauseCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = "Pause All";
  c.type = "Pause";
  c.durationSec = 0.0;
  c.colourHex = "E6B45D";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertResumeCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = "Resume All";
  c.type = "Resume";
  c.durationSec = 0.0;
  c.colourHex = "54C78A";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

juce::String ProjectStore::insertPlaylistCue(int afterIndex)
{
  CueDefinition c;
  c.id = newId();
  c.number = juce::String((int) project.cues.size() + 1).paddedLeft('0', 2);
  c.name = cuedeck::u8s(u8"Lista");
  c.type = "Playlist";
  c.durationSec = 0.0;
  c.colourHex = "E6B45D";
  c.transition = "Manual";

  int insertAt = (int) project.cues.size();
  if (afterIndex >= 0 && afterIndex < (int) project.cues.size())
    insertAt = afterIndex + 1;
  project.cues.insert(project.cues.begin() + insertAt, std::move(c));
  dirty = true;
  return project.cues[(size_t) insertAt].id;
}

bool ProjectStore::cycleGroupMode(const juce::String& cueId)
{
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    if (! c.type.equalsIgnoreCase("Group"))
      return false;
    // Não cicla para Stems: GO recusa até haver cursor único.
    if (c.groupMode.equalsIgnoreCase("Sequential") || c.groupMode.equalsIgnoreCase("Sequencial"))
      c.groupMode = "Parallel";
    else
      c.groupMode = "Sequential";
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateCueOutput(const juce::String& cueId, const juce::String& busId)
{
  for (auto& c : project.cues)
  {
    if (c.id != cueId)
      continue;
    if (c.busSends.empty())
      c.busSends.push_back({ busId, c.gainDb });
    else
      c.busSends.front().busId = busId;
    dirty = true;
    return true;
  }
  return false;
}

bool ProjectStore::updateSelectedCueGainFade(const juce::String& cueId, double gainDb, double fadeSec)
{
  for (auto& c : project.cues)
  {
    if (c.id == cueId)
    {
      // Só o ganho/fade da cue. Não espelhar para busSends — isso anulava
      // o slider na reprodução (voiceGain + send cancelavam-se).
      if (c.type.equalsIgnoreCase("Fade"))
      {
        c.gainDb = gainDb;
        for (auto& send : c.busSends)
          send.gainDb = gainDb;
      }
      else
      {
        c.gainDb = gainDb;
      }
      c.fadeSec = fadeSec;
      c.fadeOutSec = fadeSec;
      dirty = true;
      return true;
    }
  }
  return false;
}

juce::var ProjectStore::toVar() const
{
  auto* root = new juce::DynamicObject();
  root->setProperty("schemaVersion", project.schemaVersion);
  root->setProperty("id", project.id);
  root->setProperty("name", project.name);
  root->setProperty("sampleRate", project.sampleRate);
  root->setProperty("bufferSize", project.bufferSize);
  {
    juce::Array<juce::var> slots;
    for (const auto& s : project.deviceSlots)
    {
      auto* o = new juce::DynamicObject();
      o->setProperty("id", s.id);
      o->setProperty("deviceName", s.deviceName);
      o->setProperty("enabled", s.enabled);
      o->setProperty("isMasterClock", s.isMasterClock);
      o->setProperty("openChannelCount", s.openChannelCount);
      slots.add(juce::var(o));
    }
    root->setProperty("deviceSlots", juce::var(slots));
  }
  root->setProperty("stopAllFadeSec", project.stopAllFadeSec);
  root->setProperty("midiInputDeviceId", project.midiInputDeviceId);
  root->setProperty("midiInputDeviceName", project.midiInputDeviceName);
  root->setProperty("midiOutputDeviceId", project.midiOutputDeviceId);
  root->setProperty("midiOutputDeviceName", project.midiOutputDeviceName);
  root->setProperty("midiClockOutEnabled", project.midiClockOutEnabled);
  root->setProperty("midiClockOutBpm", project.midiClockOutBpm);
  root->setProperty("primaryClockLossPolicy", project.primaryClockLossPolicy);
  if (project.windowState.present)
    root->setProperty("windowState", UiWindowStateStore::toVar(project.windowState));
  {
    juce::Array<juce::var> midi;
    for (const auto& b : project.midiBindings)
    {
      auto* o = new juce::DynamicObject();
      o->setProperty("kind", b.kind);
      o->setProperty("number", b.number);
      o->setProperty("channel", b.channel);
      o->setProperty("command", b.command);
      midi.add(juce::var(o));
    }
    root->setProperty("midiBindings", juce::var(midi));
  }
  {
    juce::Array<juce::var> snaps;
    for (const auto& s : project.snapshots)
    {
      auto* o = new juce::DynamicObject();
      o->setProperty("id", s.id);
      o->setProperty("name", s.name);
      juce::Array<juce::var> gains;
      for (const auto& g : s.busGains)
      {
        auto* gg = new juce::DynamicObject();
        gg->setProperty("busId", g.busId);
        gg->setProperty("gainDb", g.gainDb);
        gains.add(juce::var(gg));
      }
      o->setProperty("busGains", juce::var(gains));
      snaps.add(juce::var(o));
    }
    root->setProperty("snapshots", juce::var(snaps));
  }

  juce::Array<juce::var> cues;
  for (const auto& c : project.cues)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("id", c.id);
    o->setProperty("number", c.number);
    o->setProperty("name", c.name);
    o->setProperty("type", c.type);
    o->setProperty("mediaPath", c.mediaPath);
    o->setProperty("colourHex", c.colourHex);
    o->setProperty("notes", c.notes);
    o->setProperty("durationSec", c.durationSec);
    o->setProperty("startSec", c.startSec);
    o->setProperty("endSec", c.endSec);
    o->setProperty("gainDb", c.gainDb);
    if (std::abs(c.normalizeOffsetDb) >= 0.01)
      o->setProperty("normalizeOffsetDb", c.normalizeOffsetDb);
    o->setProperty("fadeInSec", c.fadeInSec);
    o->setProperty("fadeOutSec", c.fadeOutSec > 0.0 ? c.fadeOutSec : c.fadeSec);
    o->setProperty("fadeSec", c.fadeOutSec > 0.0 ? c.fadeOutSec : c.fadeSec);
    o->setProperty("loop", c.loop);
    o->setProperty("stopPreviousOnGo", c.stopPreviousOnGo);
    o->setProperty("enabled", c.enabled);
    o->setProperty("transition", c.transition);
    if (c.entryDelaySec > 0.0)
      o->setProperty("entryDelaySec", c.entryDelaySec);
    juce::Array<juce::var> sends;
    for (const auto& s : c.busSends)
    {
      auto* so = new juce::DynamicObject();
      so->setProperty("busId", s.busId);
      so->setProperty("gainDb", s.gainDb);
      sends.add(juce::var(so));
    }
    o->setProperty("busSends", juce::var(sends));
    juce::Array<juce::var> childIds;
    for (const auto& childId : c.childCueIds)
      childIds.add(childId);
    o->setProperty("childCueIds", juce::var(childIds));
    o->setProperty("groupMode", c.groupMode.isNotEmpty() ? c.groupMode : juce::String("Parallel"));
    // Serialize pluginChain
    juce::Array<juce::var> pluginChainArray;
    for (const auto& plugin : c.pluginChain.plugins)
    {
      auto* po = new juce::DynamicObject();
      po->setProperty("id", plugin.id);
      po->setProperty("name", plugin.name);
      po->setProperty("pluginIdentifier", plugin.pluginIdentifier);
      po->setProperty("stateXml", plugin.stateXml);
      po->setProperty("enabled", plugin.enabled);
      pluginChainArray.add(juce::var(po));
    }
    o->setProperty("pluginChain", juce::var(pluginChainArray));
    if (c.audioEdit.has_value() && ! c.audioEdit->isEmpty())
      o->setProperty("audioEdit", cuedeck::audio::AudioEditOps::toVar(*c.audioEdit));
    juce::Array<juce::var> marks;
    for (const auto& m : c.rehearsalMarks)
    {
      auto* mo = new juce::DynamicObject();
      mo->setProperty("id", m.id);
      mo->setProperty("name", m.name);
      mo->setProperty("timeSec", m.timeSec);
      mo->setProperty("warnInShow", m.warnInShow);
      mo->setProperty("warnAheadSec", m.warnAheadSec);
      marks.add(juce::var(mo));
    }
    if (! marks.isEmpty())
      o->setProperty("rehearsalMarks", juce::var(marks));
    cues.add(juce::var(o));
  }
  root->setProperty("cues", juce::var(cues));

  juce::Array<juce::var> buses;
  for (const auto& b : project.buses)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("id", b.id);
    o->setProperty("name", b.name);
    o->setProperty("role", b.role);
    o->setProperty("gainDb", b.gainDb);
    o->setProperty("muted", b.muted);
    o->setProperty("solo", b.solo);
    o->setProperty("deviceLabel", b.deviceLabel);
    o->setProperty("accentHex", b.accentHex);
    o->setProperty("masterLimiterEnabled", b.masterLimiterEnabled);
    o->setProperty("masterLimiterCeilingDb", b.masterLimiterCeilingDb);
    juce::Array<juce::var> plugins;
    for (const auto& plugin : b.pluginChain.plugins)
    {
      auto* entry = new juce::DynamicObject();
      entry->setProperty("id", plugin.id);
      entry->setProperty("name", plugin.name);
      entry->setProperty("pluginIdentifier", plugin.pluginIdentifier);
      entry->setProperty("stateXml", plugin.stateXml);
      entry->setProperty("enabled", plugin.enabled);
      plugins.add(juce::var(entry));
    }
    o->setProperty("pluginChain", juce::var(plugins));
    buses.add(juce::var(o));
  }
  root->setProperty("buses", juce::var(buses));

  juce::Array<juce::var> pads;
  for (const auto& p : project.pads)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("id", p.id.isNotEmpty() ? p.id : ("pad." + juce::String(p.number)));
    o->setProperty("number", p.number);
    o->setProperty("name", p.name);
    o->setProperty("mediaPath", p.mediaPath);
    o->setProperty("busId", p.busId);
    o->setProperty("colourHex", p.colourHex);
    o->setProperty("durationSec", p.durationSec);
    o->setProperty("outputLabel", p.outputLabel);
    o->setProperty("mode", cuedeck::cues::padModeToString(p.mode));
    if (p.loop)
      o->setProperty("loop", true);
    if (std::abs(p.gainDb) > 1.0e-9)
      o->setProperty("gainDb", p.gainDb);
    pads.add(juce::var(o));
  }
  if (! pads.isEmpty())
    root->setProperty("pads", juce::var(pads));

  juce::Array<juce::var> routing;
  for (const auto& r : project.routing)
  {
    auto* o = new juce::DynamicObject();
    o->setProperty("busId", r.busId);
    o->setProperty("deviceEndpointId", r.deviceEndpointId);
    o->setProperty("deviceLabel", r.deviceLabel);
    juce::Array<juce::var> ch;
    for (auto c : r.channels)
      ch.add(c);
    o->setProperty("channels", juce::var(ch));
    routing.add(juce::var(o));
  }
  root->setProperty("routing", juce::var(routing));
  return juce::var(root);
}

bool ProjectStore::migrateSchemaStep(Project& p, int fromVersion, juce::String& error)
{
  // fromVersion = N significa «já no schema N»; avançar para N+1.
  if (fromVersion == 1)
  {
    // v1 → v2: endpoints legados → slots; garantir 4 deviceSlots.
    ensureDeviceSlots(p);
    migrateRoutingEndpoints(p);
    p.schemaVersion = 2;
    return true;
  }

  error = cuedeck::u8s(u8"Não há migração definida de schema ")
          + juce::String(fromVersion) + cuedeck::u8s(u8" para ")
          + juce::String(fromVersion + 1) + ".";
  return false;
}

bool ProjectStore::fromVar(const juce::var& root, juce::String& error)
{
  lastLoadFromSchema = 0;

  if (! root.isObject())
  {
    error = cuedeck::u8s(u8"Raiz JSON inválida.");
    return false;
  }

  // Ficheiros muito antigos sem campo → tratar como schema 1.
  int fileSchema = root.hasProperty("schemaVersion") ? (int) root["schemaVersion"] : 1;
  if (fileSchema <= 0)
    fileSchema = 1;

  if (fileSchema > kProjectSchemaCurrent)
  {
    error = cuedeck::u8s(u8"Este projecto foi gravado com uma versão mais recente do CueDeck (schema ")
            + juce::String(fileSchema)
            + cuedeck::u8s(u8").\n\nEsta aplicação só lê até ao schema ")
            + juce::String(kProjectSchemaCurrent)
            + cuedeck::u8s(u8".\nActualize o CueDeck para abrir este ficheiro.");
    return false;
  }

  if (fileSchema < kProjectSchemaMinSupported)
  {
    error = cuedeck::u8s(u8"Este projecto usa um schema demasiado antigo (")
            + juce::String(fileSchema) + cuedeck::u8s(u8").\n")
            + cuedeck::u8s(u8"O mínimo suportado é ")
            + juce::String(kProjectSchemaMinSupported) + ".";
    return false;
  }

  Project next;
  next.schemaVersion = fileSchema;
  next.id = root["id"].toString();
  next.name = root["name"].toString();
  next.sampleRate = (int) root["sampleRate"];
  next.bufferSize = root.hasProperty("bufferSize") ? (int) root["bufferSize"] : 256;
  if (auto* slots = root["deviceSlots"].getArray())
  {
    for (const auto& item : *slots)
    {
      DeviceSlotDefinition s;
      s.id = item.getProperty("id", {}).toString();
      s.deviceName = item.getProperty("deviceName", {}).toString();
      s.enabled = (bool) item.getProperty("enabled", false);
      s.isMasterClock = (bool) item.getProperty("isMasterClock", false);
      s.openChannelCount = (int) item.getProperty("openChannelCount", 0);
      if (s.id.isNotEmpty())
        next.deviceSlots.push_back(std::move(s));
    }
  }
  ensureDeviceSlots(next);
  next.stopAllFadeSec = (double) root.getProperty("stopAllFadeSec", 0.1);
  next.midiInputDeviceId = root.getProperty("midiInputDeviceId", {}).toString();
  next.midiInputDeviceName = root.getProperty("midiInputDeviceName", {}).toString();
  next.midiOutputDeviceId = root.getProperty("midiOutputDeviceId", {}).toString();
  next.midiOutputDeviceName = root.getProperty("midiOutputDeviceName", {}).toString();
  next.midiClockOutEnabled = (bool) root.getProperty("midiClockOutEnabled", false);
  next.midiClockOutBpm = (double) root.getProperty("midiClockOutBpm", 120.0);
  next.primaryClockLossPolicy = root.getProperty("primaryClockLossPolicy", "ContinueInternal").toString();
  if (next.primaryClockLossPolicy.isEmpty())
    next.primaryClockLossPolicy = "ContinueInternal";
  if (root.hasProperty("windowState"))
    next.windowState = UiWindowStateStore::fromVar(root["windowState"]);
  if (auto* midi = root["midiBindings"].getArray())
  {
    for (const auto& item : *midi)
    {
      MidiBinding b;
      b.kind = item.getProperty("kind", "note").toString();
      b.number = (int) item.getProperty("number", 0);
      b.channel = (int) item.getProperty("channel", 0);
      b.command = item.getProperty("command", "Go").toString();
      if (b.kind.isNotEmpty() && b.number >= 0)
        next.midiBindings.push_back(b);
    }
  }
  if (auto* snaps = root["snapshots"].getArray())
  {
    for (const auto& item : *snaps)
    {
      SnapshotDefinition s;
      s.id = item.getProperty("id", {}).toString();
      s.name = item.getProperty("name", {}).toString();
      if (auto* gains = item["busGains"].getArray())
      {
        for (const auto& g : *gains)
        {
          BusGainSnapshot bg;
          bg.busId = g.getProperty("busId", {}).toString();
          bg.gainDb = (double) g.getProperty("gainDb", 0.0);
          if (bg.busId.isNotEmpty())
            s.busGains.push_back(bg);
        }
      }
      if (s.id.isNotEmpty())
        next.snapshots.push_back(std::move(s));
    }
  }
  if (next.id.isEmpty() || next.name.isEmpty() || next.sampleRate <= 0)
  {
    error = cuedeck::u8s(u8"Campos obrigatórios em falta.");
    return false;
  }

  if (auto* cues = root["cues"].getArray())
  {
    for (const auto& item : *cues)
    {
      CueDefinition c;
      c.id = item["id"].toString();
      c.number = item["number"].toString();
      c.name = item["name"].toString();
      c.type = item["type"].toString();
      c.mediaPath = item["mediaPath"].toString();
      c.colourHex = item.getProperty("colourHex", "39BFD0").toString();
      c.notes = item.getProperty("notes", {}).toString();
      c.durationSec = (double) item.getProperty("durationSec", 30.0);
      c.startSec = (double) item.getProperty("startSec", 0.0);
      c.endSec = (double) item.getProperty("endSec", 0.0);
      c.gainDb = (double) item.getProperty("gainDb", 0.0);
      c.normalizeOffsetDb = (double) item.getProperty("normalizeOffsetDb", 0.0);
      c.fadeSec = (double) item.getProperty("fadeSec", 0.0);
      c.fadeInSec = (double) item.getProperty("fadeInSec", 0.0);
      c.fadeOutSec = (double) item.getProperty("fadeOutSec", c.fadeSec);
      c.loop = (bool) item.getProperty("loop", false);
      c.stopPreviousOnGo = (bool) item.getProperty("stopPreviousOnGo", false);
      c.enabled = (bool) item.getProperty("enabled", true);
      c.transition = item.getProperty("transition", "Manual").toString();
      c.entryDelaySec = juce::jmax(0.0, (double) item.getProperty("entryDelaySec", 0.0));
      if (auto* sends = item["busSends"].getArray())
        for (const auto& s : *sends)
          c.busSends.push_back({ s["busId"].toString(), (double) s["gainDb"] });
      if (auto* childIds = item["childCueIds"].getArray())
        for (const auto& childId : *childIds)
        {
          const auto text = childId.toString();
          if (text.isNotEmpty())
            c.childCueIds.push_back(text);
        }
      if (item.hasProperty("groupMode"))
      {
        const auto mode = item["groupMode"].toString();
        if (mode.isNotEmpty())
          c.groupMode = mode;
      }
      // Restaurar a ordem, o estado e o bypass sem carregar código externo.
      if (auto* plugins = item["pluginChain"].getArray())
      {
        for (const auto& entry : *plugins)
        {
          if (! entry.isObject())
          {
            error = cuedeck::u8s(u8"Entrada inválida na cadeia de plugins.");
            return false;
          }
          PluginDefinition plugin;
          plugin.id = entry.getProperty("id", {}).toString();
          plugin.name = entry.getProperty("name", {}).toString();
          plugin.pluginIdentifier = entry.getProperty("pluginIdentifier", {}).toString();
          plugin.stateXml = entry.getProperty("stateXml", {}).toString();
          plugin.enabled = (bool) entry.getProperty("enabled", true);
          c.pluginChain.plugins.push_back(std::move(plugin));
        }
      }
      if (item.hasProperty("audioEdit"))
      {
        cuedeck::audio::AudioEditDocument doc;
        juce::String editError;
        if (cuedeck::audio::AudioEditOps::fromVar(item["audioEdit"], doc, editError))
          c.audioEdit = std::move(doc);
        else if (editError.isNotEmpty())
        {
          error = editError;
          return false;
        }
      }
      if (auto* marks = item["rehearsalMarks"].getArray())
      {
        for (const auto& entry : *marks)
        {
          if (! entry.isObject())
            continue;
          RehearsalMark m;
          m.id = entry.getProperty("id", {}).toString();
          m.name = entry.getProperty("name", {}).toString();
          m.timeSec = (double) entry.getProperty("timeSec", 0.0);
          m.warnInShow = (bool) entry.getProperty("warnInShow", false);
          m.warnAheadSec = (double) entry.getProperty("warnAheadSec", 0.0);
          if (m.id.isEmpty())
            m.id = newId();
          c.rehearsalMarks.push_back(std::move(m));
        }
      }
      next.cues.push_back(std::move(c));
    }
  }

  if (auto* buses = root["buses"].getArray())
  {
    for (const auto& item : *buses)
    {
      BusDefinition b;
      b.id = item["id"].toString();
      b.name = item["name"].toString();
      b.role = item["role"].toString();
      b.gainDb = (double) item["gainDb"];
      b.muted = (bool) item["muted"];
      b.solo = (bool) item.getProperty("solo", false);
      b.deviceLabel = item.getProperty("deviceLabel", "WASAPI default").toString();
      b.accentHex = item.getProperty("accentHex", "54C78A").toString();
      b.masterLimiterEnabled = (bool) item.getProperty("masterLimiterEnabled", false);
      b.masterLimiterCeilingDb = (double) item.getProperty("masterLimiterCeilingDb", -1.0);
      if (auto* plugins = item["pluginChain"].getArray())
      {
        for (const auto& entry : *plugins)
        {
          if (! entry.isObject())
          {
            error = cuedeck::u8s(u8"Entrada inválida na cadeia de plugins da saída.");
            return false;
          }
          PluginDefinition plugin;
          plugin.id = entry.getProperty("id", {}).toString();
          plugin.name = entry.getProperty("name", {}).toString();
          plugin.pluginIdentifier = entry.getProperty("pluginIdentifier", {}).toString();
          plugin.stateXml = entry.getProperty("stateXml", {}).toString();
          plugin.enabled = (bool) entry.getProperty("enabled", true);
          b.pluginChain.plugins.push_back(std::move(plugin));
        }
      }
      next.buses.push_back(std::move(b));
    }
  }

  if (auto* routing = root["routing"].getArray())
  {
    for (const auto& item : *routing)
    {
      RoutingEntry r;
      r.busId = item["busId"].toString();
      r.deviceEndpointId = item["deviceEndpointId"].toString();
      r.deviceLabel = item.getProperty("deviceLabel", "").toString();
      if (auto* ch = item["channels"].getArray())
        for (const auto& c : *ch)
          r.channels.push_back((int) c);
      next.routing.push_back(std::move(r));
    }
  }

  if (auto* pads = root["pads"].getArray())
  {
    for (const auto& item : *pads)
    {
      cuedeck::cues::PadDefinition p;
      p.id = item.getProperty("id", {}).toString();
      p.number = (int) item.getProperty("number", 1);
      p.name = item.getProperty("name", {}).toString();
      p.mediaPath = item.getProperty("mediaPath", {}).toString();
      p.busId = item.getProperty("busId", "bus.pa").toString();
      p.colourHex = item.getProperty("colourHex", "354152").toString();
      p.durationSec = (double) item.getProperty("durationSec", 10.0);
      p.outputLabel = item.getProperty("outputLabel", "PA").toString();
      p.mode = cuedeck::cues::padModeFromString(item.getProperty("mode", "Restart").toString());
      p.loop = (bool) item.getProperty("loop", false);
      p.gainDb = juce::jlimit(-60.0, 12.0, (double) item.getProperty("gainDb", 0.0));
      if (p.id.isEmpty())
        p.id = "pad." + juce::String(p.number);
      next.pads.push_back(std::move(p));
    }
  }

  // Compatibilidade defensiva: endpoints legados em qualquer schema ≥1.
  migrateRoutingEndpoints(next);

  // Migração para a frente até kProjectSchemaCurrent.
  for (int v = next.schemaVersion; v < kProjectSchemaCurrent; ++v)
  {
    if (! migrateSchemaStep(next, v, error))
      return false;
  }
  next.schemaVersion = kProjectSchemaCurrent;

  // Chave legada "editor" (EditDocument) é ignorada de propósito.

  project = std::move(next);
  if (fileSchema < kProjectSchemaCurrent)
  {
    lastLoadFromSchema = fileSchema;
    dirty = true; // próxima gravação escreve o schema actual
  }
  else
  {
    lastLoadFromSchema = 0;
    dirty = false;
  }
  return true;
}

bool ProjectStore::saveToFile(const juce::File& file, juce::String& error)
{
  // Escrita atómica: temp no mesmo directório + replace. Backups rotativos .bak1–.bak3.
  const auto parent = file.getParentDirectory();
  if (! parent.exists())
  {
    if (! parent.createDirectory())
    {
      error = cuedeck::u8s(u8"Não foi possível criar a pasta do projecto.");
      return false;
    }
  }

  const auto text = juce::JSON::toString(toVar(), true);
  const auto temp = parent.getChildFile(file.getFileName() + ".tmp-write");
  if (! temp.replaceWithText(text))
  {
    error = cuedeck::u8s(u8"Não foi possível escrever o ficheiro temporário.");
    return false;
  }

  if (file.existsAsFile())
  {
    const auto bak1 = file.getSiblingFile(file.getFileName() + ".bak1");
    const auto bak2 = file.getSiblingFile(file.getFileName() + ".bak2");
    const auto bak3 = file.getSiblingFile(file.getFileName() + ".bak3");
    bak3.deleteFile();
    if (bak2.existsAsFile())
      bak2.moveFileTo(bak3);
    if (bak1.existsAsFile())
      bak1.moveFileTo(bak2);
    if (! file.copyFileTo(bak1))
    {
      temp.deleteFile();
      error = cuedeck::u8s(u8"Não foi possível criar o backup rotativo.");
      return false;
    }
  }

  if (! temp.moveFileTo(file))
  {
    // Fallback: se o move falhar (ex. destino aberto), tentar replace directo do temp.
    if (! file.replaceWithText(temp.loadFileAsString()))
    {
      temp.deleteFile();
      error = cuedeck::u8s(u8"Não foi possível substituir o ficheiro do projecto.");
      return false;
    }
    temp.deleteFile();
  }

  dirty = false;
  return true;
}

bool ProjectStore::restoreFromLatestBackup(const juce::File& file, juce::String& error)
{
  const juce::File candidates[] = {
    file.getSiblingFile(file.getFileName() + ".bak1"),
    file.getSiblingFile(file.getFileName() + ".bak2"),
    file.getSiblingFile(file.getFileName() + ".bak3"),
  };

  for (const auto& bak : candidates)
  {
    if (! bak.existsAsFile())
      continue;
    if (loadFromFile(bak, error))
      return true;
  }

  error = cuedeck::u8s(u8"Nenhum backup rotativo encontrado junto do projecto.");
  return false;
}

bool ProjectStore::loadFromFile(const juce::File& file, juce::String& error)
{
  if (! file.existsAsFile())
  {
    error = cuedeck::u8s(u8"Ficheiro inexistente.");
    return false;
  }
  const auto parsed = juce::JSON::parse(file);
  if (parsed.isVoid())
  {
    error = cuedeck::u8s(u8"JSON inválido.");
    return false;
  }
  return fromVar(parsed, error);
}
}

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `f8106a6` (+ OscSend refuse a seguir).

Build Release + **30/30** CTest OK. Sem certificação de hardware.

### Continuação overnight

Atómico/autosave/clock-loss/stopAllFade · Espetáculo · MSC · MidiSend · Timecode · Snapshot/OscSend refuse · SessionLock · WiX · media-report · religar · diagnóstico · recentes · path-safety · OSC stub UI.

### Ainda por fazer

ASRC duas placas · VST OOP · LTC/MTC físico · Stems · 128+4h · MSI VM · MSC Q_number · OSC real · Snapshots reais

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

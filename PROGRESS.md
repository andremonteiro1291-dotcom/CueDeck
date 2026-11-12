# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `f0de142` — MidiSend + SessionLock + M7 overnight.

Build Release + **29/29** CTest OK. Sem certificação de hardware.

### Continuação overnight

Persistência atómica/autosave/clock · Espetáculo devices+anti-sleep · MSC · MidiSend · OSC stub · WiX · media-report · religar · diagnóstico · recentes · path-safety · SessionLock · stopAllFadeSec · manifesto fonte.

### Ainda por fazer

ASRC duas placas · VST OOP · LTC/MTC físico · Stems · 128+4h · MSI VM · MSC Q_number · OSC real · OSC Send cue

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

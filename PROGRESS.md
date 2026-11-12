# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `6865e94` — Timecode cue + MidiSend + M7 overnight.

Build Release + **30/30** CTest OK. Sem certificação de hardware.

### Continuação overnight (resumo)

Persistência atómica/autosave/clock-loss/stopAllFade · Espetáculo (devices + anti-sleep) · MSC Sound · MidiSend · Timecode cue · OSC stub · SessionLock · WiX `.wxs` · media-report · source-manifest · religar · diagnóstico · recentes · path-safety · preflight media.

### Ainda por fazer

ASRC duas placas · VST OOP · LTC/MTC físico · Stems · 128+4h · MSI VM · MSC Q_number · OSC real · Recall snapshots

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

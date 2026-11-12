# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `b181dde` — SessionLock + OSC stub + stopAllFade + M7 overnight.

Build Release + **28/28** CTest OK. Sem certificação de hardware.

### Continuação overnight (esta sessão)

| Área | Estado |
| --- | --- |
| Persistência | atómico + `.bak1–3`, autosave 30s, Clock OUT, stopAllFadeSec, clock-loss |
| Espetáculo | bloqueia devices/media/religar; anti-sleep Windows |
| Sync/controlo | MSC Sound GO/STOP/RESUME; OSC declarado não implementado |
| M7 | WiX `.wxs`, media-report, source-manifest, religar, diagnóstico, recentes |
| Robustez | path-traversal, preflight media, SessionLock (fecho sujo) |

### Ainda por fazer

ASRC duas placas · VST OOP · LTC/MTC físico · Stems · 128+4h · MSI VM · MSC Q_number · OSC real

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

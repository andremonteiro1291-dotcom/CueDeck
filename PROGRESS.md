# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `0e7ccf1` — OSC stub honesto + stopAllFade + M7 overnight.

Build Release + **28/28** CTest (última suite completa OK; smoke OK). Sem certificação de hardware.

### Continuação overnight

Clock OUT · backups atómicos · Espetáculo (devices + anti-sleep) · WiX · autosave · clock-loss · MSC · recentes · diagnóstico · path-traversal · preflight media · media-report · religar · manifesto fonte · stopAllFadeSec · OSC «não implementado».

### Ainda por fazer

ASRC duas placas · VST OOP · LTC/MTC físico · Stems · 128+4h · MSI VM · MSC Q_number · OSC real.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

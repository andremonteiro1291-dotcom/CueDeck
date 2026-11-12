# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `a89941d` — preflight media + MSC research.

Build Release + **27/27** CTest OK. Sem certificação de hardware.

### Continuação overnight (esta sessão)

- Clock OUT persistido; guardar atómico + backups; Espetáculo (devices + anti-sleep)
- WiX `.wxs`; autosave; clock-loss; MSC Sound; recentes; diagnóstico
- Path traversal media; preflight media em falta; `praticas-msc.md`

### Ainda por fazer

ASRC duas placas; VST OOP; LTC/MTC físico; Stems; 128 vozes + 4 h; MSI VM + assinatura; MSC com Q_number.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

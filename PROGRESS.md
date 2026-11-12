# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `9e44d5c` — manifesto fonte + religar + media report.

Build Release + **28/28** CTest OK. Sem certificação de hardware.

### Continuação overnight (esta sessão)

Clock OUT persistido · guardar atómico/backups · Espetáculo (devices + anti-sleep) · WiX `.wxs` · autosave · clock-loss · MSC Sound · recentes · diagnóstico · path-traversal · preflight media · relatório media portátil · religar media · manifesto reprodutibilidade.

### Ainda por fazer

ASRC duas placas · VST OOP · LTC/MTC físico · Stems · 128 vozes + 4 h · MSI VM + assinatura · MSC Q_number.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

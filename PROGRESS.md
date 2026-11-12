# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `41e34da` — path safety media.

Build Release + **27/27** CTest OK. Sem certificação de hardware.

### Entregue nesta noite (continuação)

Guardar atómico/backups, Espetáculo (devices + sem sleep), WiX .wxs, autosave, clock-loss policy, MSC Sound, recentes, diagnóstico, path-traversal media.

### Ainda por fazer

ASRC duas placas; VST OOP; LTC/MTC físico; Stems; 128 vozes + 4 h; MSI VM + assinatura.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

## Próxima tarefa exacta

Research MSC/lighting ou religar media em falta no preflight; continuar sem intervenção.

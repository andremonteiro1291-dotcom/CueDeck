# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** 440d35f — recentes + diagnóstico.

Build Release + **26/26** CTest OK. Sem certificação de hardware.

### Entregue nesta continuação overnight (resumo)

| Fatia | Notas |
| --- | --- |
| Clock OUT persistido | enabled/BPM |
| Guardar atómico + backups | `.bak1`–`.bak3` |
| Espetáculo bloqueia devices + sem sleep | `SetThreadExecutionState` |
| WiX `.wxs` honesto | exit 2 sem WiX |
| Autosave ~30 s | dirty only |
| Política perda do relógio | ContinueInternal / StopAll |
| MSC Sound mínimo | GO/STOP/RESUME |
| Recentes + diagnóstico | preferências máquina; `.md` local |

### Ainda por fazer (hardware / escala)

- ASRC duas placas; VST OOP; LTC/MTC físico; Stems cursor
- 128 vozes + 4 h; MSI em VM + assinatura

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

## Próxima tarefa exacta

Continuar fatias M7 sem hardware: research notes MSC; ou religar media externa; ou schema/path-traversal hardening na importação.

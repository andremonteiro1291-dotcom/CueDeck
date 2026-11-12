# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** a actualizar no push (base: `a966810`).

Build Release + **24/24** CTest OK. Sem certificação de hardware.

### Entregue nesta continuação overnight

| Fatia | Notas |
| --- | --- |
| Guardar atómico + backups | `.bak1`–`.bak3`; Reabrir recupera |
| Espetáculo bloqueia devices | áudio/MIDI/buffer |
| WiX `.wxs` + script honesto | exit 2 sem WiX |
| Autosave ~30 s | só se dirty |
| Política perda do relógio | ContinueInternal / StopAll |
| Sem suspensão em Espetáculo | `SetThreadExecutionState` |
| MSC Sound mínimo | GO / STOP / RESUME SysEx |

### Ainda por fazer

- ASRC medido com duas placas; VST OOP; LTC/MTC físico; Stems cursor
- 128 vozes + 4 h no PC de referência; MSI em VM + assinatura
- MSC com cues numeradas / Lighting

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

## Próxima tarefa exacta

Lista de projectos recentes; ou export de diagnóstico; ou recusar apagar cues em Espetáculo quando existir UI de apagar.

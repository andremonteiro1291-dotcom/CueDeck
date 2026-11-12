# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** a actualizar no commit desta fatia (base: `aebbb6b`).

Build Release + **23/23** CTest OK. Sem certificação de hardware.

### Entregue nesta continuação overnight

| Fatia | Notas |
| --- | --- |
| MIDI Clock OUT persistido | enabled/BPM no JSON |
| Guardar atómico + `.bak1`–`.bak3` | Reabrir tenta backup |
| Espetáculo bloqueia devices | áudio/MIDI/buffer |
| WiX `.wxs` + script | exit 2 sem WiX; MSI só com toolset |
| Perfil de carga `-RunPoolTest` | anexa `voice_pool_limit` |
| Autosave ~30 s | só se dirty |
| Política perda do relógio | ContinueInternal (omissão) / StopAll; timeout 1 s |

### Ainda por fazer

- ASRC medido com duas placas
- VST fora de processo
- LTC/MTC físico
- Cursor Stems real
- 128 vozes + ensaio 4 h no PC de referência
- MSI em VM limpa + assinatura

Coordenador a solo (limite de uso nos chats fixos).

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Build-CueDeckMsi.ps1
.\scripts\Run-VoiceLoadProfile.ps1 -RunPoolTest
```

## Próxima tarefa exacta

Impedir suspensão do Windows em modo Espetáculo; ou MSC mínimo; ou lista de projectos recentes.

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** a actualizar após picker MIDI OUT.

Build Release + **21/21** CTest OK. Sem certificação de hardware.

### Entregue nesta continuação overnight

| Fatia | Commit (resumo) |
| --- | --- |
| Preflight MIDI | aviso se a entrada não abre |
| Picker MIDI IN | preferência no JSON, sem fallback |
| Rastreio M0–M7 | `REQUIREMENTS_TRACEABILITY.md` |
| Carga / pacote | `voice_pool_limit`, scripts perfil + portátil |
| ASRC | ocupação + resample linear ≤2 frames/bloco |
| PA perdido | `audioDeviceStopped` isolado + preflight block |
| MIDI Learn | GO/Stop/Panic/Pause + `midiBindings` |
| MIDI Clock IN | ticks/BPM/SPP; não comanda áudio |
| MTC QF IN | sintético → TimecodeClock |
| Feedback GO | OUT + `MidiLoopGuard`; Thru off |
| Picker MIDI OUT | `midiOutputDeviceId` sem fallback |

### Ainda por fazer

- ASRC medido com duas placas (qualidade > linear)
- VST fora de processo
- LTC/MTC físico (não só fixtures)
- Cursor Stems real (hoje: recusa honesta)
- Full Frame MTC SysEx
- 128 vozes medidas no PC de referência
- MSI/assinatura; ensaio de carga 4 h

Os chats fixos da equipa esgotaram o limite de uso; o coordenador continua sozinho com a mesma identidade Git.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

## Próxima tarefa exacta

Full Frame MTC SysEx IN sintético; ou ensaio de carga no PC de referência.

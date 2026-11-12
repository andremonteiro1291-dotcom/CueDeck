# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `2dde1f7` — MIDI Clock OUT com F8 + Start/Stop (FA/FC).

Build Release + **22/22** CTest OK. Sem certificação de hardware.

### Entregue nesta continuação overnight

| Fatia | Notas |
| --- | --- |
| Preflight MIDI / PA / ASRC xrun | avisos e bloqueios honestos |
| Picker MIDI IN/OUT | preferências no JSON, sem fallback |
| MIDI Learn + `midiBindings` | GO/Stop/Panic/Pause persistidos |
| MIDI Clock IN | BPM/SPP; não comanda áudio |
| MTC QF + Full Frame | sintético → TimecodeClock |
| Feedback GO + `MidiLoopGuard` | Thru desligado |
| ASRC ocupação + linear | ≤2 frames/bloco |
| PA perdido isolado | sem fallback de dispositivo |
| Rastreio + scripts | `REQUIREMENTS_TRACEABILITY`, perfil, portátil+AGPL |
| VST probe | `outOfProcessHosting=false` |
| MIDI Clock OUT | F8 + FA/FC; desligado por omissão; não sincroniza o PA |

### Ainda por fazer

- ASRC medido com duas placas (qualidade > linear)
- VST fora de processo (IPC + watchdog)
- LTC/MTC físico
- Cursor Stems real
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

Perfil de carga no PC de referência (`Run-VoiceLoadProfile.ps1` preenchido); ou isolamento VST.

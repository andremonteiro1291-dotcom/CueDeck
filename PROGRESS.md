# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** a actualizar após o próximo commit (última push conhecida: `70b8c3c` Clock OUT persistido).

Build Release + CTest a validar nesta fatia. Sem certificação de hardware.

### Entregue nesta continuação overnight

| Fatia | Notas |
| --- | --- |
| Preflight MIDI / PA / ASRC xrun | avisos e bloqueios honestos |
| Picker MIDI IN/OUT | preferências no JSON, sem fallback |
| MIDI Learn + `midiBindings` | GO/Stop/Panic/Pause persistidos |
| MIDI Clock IN/OUT | BPM/SPP; F8+FA/FB/FC; não comanda/sincroniza o PA |
| MTC QF + Full Frame | sintético → TimecodeClock |
| Feedback GO + `MidiLoopGuard` | Thru desligado |
| ASRC ocupação + linear | ≤2 frames/bloco |
| PA perdido isolado | sem fallback de dispositivo |
| Guardar atómico + `.bak1`–`.bak3` | `restoreFromLatestBackup`; Reabrir tenta backup |
| Espetáculo bloqueia devices | áudio/MIDI/buffer; media já bloqueada |
| WiX `.wxs` real | `packaging/CueDeck.wxs`; script compila se WiX existir |
| Perfil de carga | `-RunPoolTest` anexa `voice_pool_limit` (não certifica 128) |
| Manual operador | save/backup, Espetáculo, MSI |

### Ainda por fazer

- ASRC medido com duas placas (qualidade > linear)
- VST fora de processo (IPC + watchdog)
- LTC/MTC físico
- Cursor Stems real
- 128 vozes medidas no PC de referência + ensaio 4 h
- MSI testado em VM limpa + assinatura

Os chats fixos da equipa esgotaram o limite de uso; o coordenador continua sozinho com a mesma identidade Git.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Build-CueDeckMsi.ps1
.\scripts\Run-VoiceLoadProfile.ps1 -RunPoolTest
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

## Próxima tarefa exacta

Autosave em background; ou política explícita de perda do relógio principal; ou harvest WiX dos assets/demo quando o WiX estiver instalado.

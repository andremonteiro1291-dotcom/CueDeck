# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Sessão sem perguntas. Build Release e **15/15** testes. Remoto em `dc00e0c` ou à frente (`git log -1`).

**Feito nesta noite:** Group paralelo/sequencial + AutoFollow; Wait + Auto-continua de áudio; saída secundária isolada; MasterRecorder; Playlist; editor no JSON; pool 16; medidores 32 slots; plugins «em processo»; Preflight; MIDI Note On (vel>0) com `handleMidiMessage`; Stems só como opção de UI avisada (motor ainda paralelo).

**Ainda por fazer:** ASRC; VST fora de processo; LTC/MTC físico; entrada MIDI de hardware ligada ao `handleMidiMessage`; cursor Stems real; 128 vozes medidas; instalador; ensaio de carga. Não certificar hardware.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Remoto a actualizar após MIDI físico. Sessão sem perguntas. Build Release e **15/15** testes.

**Feito nesta noite:** Group paralelo/sequencial + AutoFollow; Stems recusado no GO; Wait + Auto-continua; saída secundária isolada; MasterRecorder; Playlist; editor no JSON; pool 16; medidores 32 slots; plugins «em processo»; Preflight; MIDI Note On com `handleMidiMessage` e abertura do primeiro `MidiInput` disponível; nota de mapa MIDI nas definições; pesquisa do instalador.

**Ainda por fazer:** ASRC; VST fora de processo; LTC/MTC físico; cursor Stems; escolha de dispositivo MIDI; 128 vozes medidas; instalador; ensaio de carga. Não certificar hardware.

Os chats fixos esgotaram o limite de uso; o coordenador continua sozinho com a mesma identidade nos commits.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

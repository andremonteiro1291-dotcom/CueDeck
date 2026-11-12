# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Remoto em `926fb2d`. Sessão sem perguntas. Build Release e **15/15** testes.

**Feito nesta noite:** Group paralelo/sequencial + AutoFollow; Stems recusado no GO (sem fingir); Wait + Auto-continua de áudio; saída secundária isolada; MasterRecorder; Playlist; editor no JSON; pool 16; medidores 32 slots; plugins «em processo»; Preflight; MIDI Note On (vel>0) com `handleMidiMessage` (falta ligar o dispositivo MIDI físico).

**Ainda por fazer:** ASRC; VST fora de processo; LTC/MTC físico; `MidiInput` → `handleMidiMessage`; cursor Stems real; 128 vozes medidas; instalador; ensaio de carga. Não certificar hardware.

O chat GitHub atingiu limite de uso; os últimos commits foram feitos pelo coordenador com a mesma identidade. A equipa continua nos chats fixos quando o limite permitir.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

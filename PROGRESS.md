# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Remoto em `dea8687` ou à frente. Sessão sem perguntas. Build Release e **15/15** testes.

**Feito nesta noite:** Group paralelo + AutoFollow do último filho; Wait com `armWait`; Auto-continua de áudio no mesmo GO; saída secundária; MasterRecorder; Playlist; editor no JSON; pool 16 que recusa; plugins «em processo»; PreflightService + faixa não modal; pesquisas associadas.

**A seguir:** Group sequencial (`groupMode`), ASRC, falha isolada de dispositivo, escala medida, VST isolado, sync físico, instalador. Não certificar hardware.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
```

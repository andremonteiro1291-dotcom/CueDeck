# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Sessão sem perguntas. Build Release e **15/15** testes. Remoto em `aecc202` ou à frente (ver `git log -1`).

**Feito nesta noite:** Group paralelo e sequencial (`groupMode`); AutoFollow do último filho no paralelo; Wait com `armWait`; Auto-continua de áudio no mesmo GO; saída secundária (click sem fallback; paragem secundária não mata o PA); MasterRecorder; Playlist; editor no JSON com corte; pool 16 que recusa; medidores com 32 slots (não medidos); plugins «em processo»; PreflightService + faixa não modal.

**Ainda por fazer:** ASRC; queda do dispositivo principal isolada de políticas mais finas; 128 vozes/32 masters *medidos*; VST fora de processo; LTC/MTC de espetáculo; instalador; ensaio de carga. Não certificar hardware.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

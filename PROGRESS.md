# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Remoto em `6683984`. Sessão sem perguntas. Build Release e **15/15** testes.

**Feito nesta noite:** Group paralelo + AutoFollow do último filho; Wait com `armWait`; saída secundária (click sem fallback para o PA); MasterRecorder; Playlist sequencial; editor no JSON com corte não destrutivo; pool de 16 vozes que recusa em vez de roubar; aviso de plugins em processo; PreflightService + faixa não modal nas definições; pesquisas Wait/Playlist/editor/escala/VST/preflight.

**Ainda por fazer:** ASRC; falha isolada de dispositivo; 128 vozes/32 masters medidos; VST fora de processo; LTC/MTC de espetáculo; instalador; ensaio de carga. Não certificar hardware.

## Chats fixos

| Função | Chat |
|---|---|
| Pesquisador | Pesquisar práticas de cues |
| Frontend | Frontend janela Cues |
| Backend | Backend início e fim |
| Tester | Tester escreve prova standby |
| Avaliador | Avaliar projeto completo |
| GitHub | GitHub commits explicados |

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

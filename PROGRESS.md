# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Sessão sem perguntas ao operador. Build Release e **15/15** testes. Remoto em `57ff152` ou à frente.

**Feito nesta noite (além do que já estava):** Group paralelo + AutoFollow do último filho; Wait com contagem na audio thread; saída secundária para click sem fallback para o PA; MasterRecorder (FIFO + worker); Playlist sequencial; editor opcional no JSON com `splitClip`/`rippleDelete`; aviso «plugins em processo»; pool de 16 vozes que recusa em vez de roubar; pesquisas Wait/Playlist/editor/escala/VST/preflight.

**Ainda por fazer (honestamente):** ASRC entre relógios; falha isolada de dispositivo; 128 vozes/32 masters *medidos*; VST fora de processo; LTC/MTC de espetáculo; instalador/preflight UI; ensaio de carga. Não certificar hardware.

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

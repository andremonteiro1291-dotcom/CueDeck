# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Sessão sem perguntas ao operador. Build Release e **14/14** testes a passar.

**Feito e no código:** aplicação Release, WAV e importação, ganho ao vivo, biblioteca na vista Cues, inspector com região e waveform real, standby separada da selecção, GO na standby, início/fim/fade-in/fade-out/loop, Auto-segue no fim natural, PANIC até Rearmar, modos Preparação/Espetáculo/Ensaio, preview e click fora do PA, acentos via `cuedeck::u8s`, Group paralelo com `childCueIds`, Wait com `armWait` na audio thread, saída secundária por FIFO (click sem fallback para o PA), gravação do master PA em thread de disco (`MasterRecorder`), Playlist sequencial (primeiro filho no GO, cadeia no fim natural).

**Próxima tarefa exacta:** UI/labels da Playlist, teste de scheduler da Playlist, editor no projecto (corte/ripple mínimo), depois escala de vozes. Não certificar hardware.

## Chats fixos

Não abrir chats novos para a mesma função.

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

Testes físicos ASIO, LTC de hardware e 128 vozes continuam por medir. Não afirmar compatibilidade de drivers.

# PROGRESS — CueDeck

Última actualização: 2026-11-12

## Checkpoint

O repositório privado está em `d27cf6b` ou à frente, se o chat GitHub já tiver enviado mais. A sessão continua sozinha, sem perguntas ao operador.

**Feito e no código:** aplicação Release, WAV e importação, ganho ao vivo, biblioteca na vista Cues, inspector com região e waveform real, standby separada da selecção, GO na standby, início/fim/fade-in/fade-out/loop, Auto-segue no fim natural, PANIC até Rearmar, modos Preparação/Espetáculo/Ensaio, preview e click fora do PA, acentos via `cuedeck::u8s`.

**Próxima tarefa exacta:** Group paralelo. Sem membros, o GO não toca e a standby não avança. Com membros Audio prontos, disparam no mesmo GO. Pesquisa em `docs/research/praticas-tipos-de-cue.md`. A seguir: duas interfaces sem fallback (`docs/research/praticas-duas-interfaces.md`) e gravação dos masters (`docs/research/praticas-gravacao-masters.md`). Não certificar hardware.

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

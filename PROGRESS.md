# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight)

## Checkpoint

Sessão sem perguntas ao operador. Build Release e **15/15** testes a passar. Remoto em `4af9e2d` ou à frente após o push do editor.

**Feito e no código:** Group paralelo, Wait com `armWait`, saída secundária (click sem fallback para o PA), gravação do master PA (`MasterRecorder`), Playlist sequencial, editor opcional no JSON do projecto (`splitClip` / `rippleDelete`), corte não destrutivo na Timeline (tecla S). GO não lê o editor.

**Próxima tarefa exacta:** medir/preparar escala de vozes (pool reservado, sem prometer 128), isolamento VST, sync físico. Não certificar hardware.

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

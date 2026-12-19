# COORD — Coordenação

## Responsabilidade

Visão global, prioridades, critérios de aceitação, propriedade de ficheiros, integração e estado do projeto. Não repete análises já concluídas pelos especialistas. Pode executar tarefas simples diretamente.

## Ficheiros que controla

`CMakeLists.txt`, `CMakePresets.json`, `src/app/AppSession.*`, `src/app/Main.cpp`, `src/ui/MainComponent.*`, `docs/PROGRESS.md`, `docs/REQUIREMENTS_TRACEABILITY.md`, `docs/office/**`.

## Estado atual confirmado

- `main` @ `e2036dc` + working tree não commitada (VST3 por saída, AUDIO-02, QA-01, docs).
- `CueDeck` Release compila; **CTest 40/40** verificado 2026-12-07.
- Retoma de subagentes entre sessões: **não suportada** (ver README); continuidade por ficheiros + Memory.
- SYNC (LTC/MTC) suspenso até pedido explícito.

## Decisões importantes

- A continuidade assenta em ficheiros, porque a ferramenta não retoma chats antigos. Isto está escrito e não será apresentado como "o mesmo chat".
- Um especialista ativo por omissão. Paralelismo só com tarefas genuinamente independentes.
- `PLUGINS` não arranca em paralelo com AUDIO-01 por conflito de ficheiros.
- Não se declara concluído nada que a secção 7 do pedido proíbe.

## Ficheiros relevantes

`docs/PROGRESS.md`, `docs/REQUIREMENTS_TRACEABILITY.md`, `docs/limitacoes.md`, `docs/contracts/agent_file_ownership.md`, `docs/office/agents.json`.

## Última alteração

2026-11-13 01:53 UTC — arranque do escritório, inventário verificado e estrutura de continuidade criada.

## Testes executados

- `cmake --build ... --target CueDeck` → compila, 0 erros, 0 avisos.
- `ctest --preset windows-msvc-release` → reporta 39/39, **número não fiável**. Real: 35 testes compilam. Prova e reprodução em `QA.md`.
- Sem baseline de testes válido até QA-01 estar concluída. Não repetir "39/39" como se fosse verdade.

## Problemas pendentes

- `docs/PROGRESS.md` e `docs/REQUIREMENTS_TRACEABILITY.md` não mencionam a persistência da cadeia de plugins (commit `e2036dc`), nem o facto de o motor ainda não a aplicar. Corrigir na integração de AUDIO-01.
- `docs/limitacoes.md` afirma que cues Stop/Pause/Resume são "All". O código mostra `stopCue`/`pauseResumeCue` por cue na UI e `TransportCue::Stop/Pause/Resume` a chamar `stopAllWithFade`/`pauseAll`/`resumeAll` nos dispatches. A redação precisa de ser verificada antes de a repetir.
- `docs/equipa.md` e `docs/contracts/agent_wave2.md` descrevem papéis antigos com IDs de sessão mortos. Não apagar sem decidir: ou se aponta para `docs/office`, ou se remove.

## Próximo passo

Persistência VST3 (`stateXml` / `enabled`). AUDIO-04 concluído. Sem commit sem autorização.

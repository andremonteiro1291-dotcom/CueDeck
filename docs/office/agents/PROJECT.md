# PROJECT — Projetos e persistência

## Responsabilidade

Guardar, abrir, Guardar como e projetos recentes; media portátil e recuperação de ficheiros em falta; autosave, backups e recuperação após falha; versionamento e migração do formato; persistência de cues, pads, editor, routing, MIDI, timecode, plugins e layouts.

## Ficheiros que controla

`src/persistence/**`, `src/app/SessionLock.*`, `src/app/PreflightService.*`, testes `project_roundtrip_test.cpp`, `recent_projects_test.cpp`, `path_safety_test.cpp`, `media_relinker_test.cpp`.

## Estado atual confirmado

Verificado por leitura de código:

- `schemaVersion = 1`. Qualquer outro valor é **recusado** com "schemaVersion não suportada." — não há migração, há recusa explícita. É honesto, mas limita evolução futura.
- Gravação atómica em `ProjectStore::saveToFile`, com `restoreFromLatestBackup` e backups rotativos `.bak1`–`.bak3`.
- Autosave em `MainComponent::timerCallback` (~30 s), desligado em modo Espetáculo.
- `PathSafety` rejeita `..`, caminhos absolutos e trailing `/`; `media_relinker` realiga por nome de ficheiro.
- `PluginChain` é persistido em cues **e** em saídas, com teste de ida e volta em `project_roundtrip` (linhas 12–45).
- `RecentProjectsStore` guarda preferências da máquina.
- `SessionLock` deteta reabertura após falha parada e não faz autoplay.

## Decisões importantes

- Recusar uma versão de schema desconhecida é melhor do que adivinhar. Mas obriga a planear a migração antes de mudar o schema.
- Nunca sobrescrever `.env` nem ficheiros do utilizador sem confirmação.
- Media importada pelo operador não é versionada.

## Última alteração

Commit `e2036dc` — persistência da cadeia de plugins por saída. Feito por sessão anterior ao escritório.

## Testes executados

`project_roundtrip`, `recent_projects`, `path_safety`, `media_relinker`, `snapshot_recall` aprovados no baseline 39/39. `project_roundtrip` cobre a cadeia de plugins em cues e saídas.

## Problemas pendentes

- Sem caminho de migração: schema diferente de 1 é rejeitado.
- Snapshots cobrem apenas ganhos de bus, não plugins nem estado de UI.
- `docs/PROGRESS.md` e `docs/REQUIREMENTS_TRACEABILITY.md` ainda não registam o commit `e2036dc`.

## Próximo passo

Nenhum imediato. Candidato futuro: migração de schema com teste de ida e volta entre versões, a decidir pelo COORD.

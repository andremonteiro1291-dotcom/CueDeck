# Plano de tarefas — escritório CueDeck

Criado em 2026-11-13 pelo COORD. Este ficheiro é o **quadro de tarefas**. `README.md` dá o estado; este documento dá o trabalho.

## Regras de atribuição

- Um ficheiro tem **um único dono por tarefa**. Dois especialistas nunca editam o mesmo ficheiro ao mesmo tempo.
- Tarefas em paralelo só quando os conjuntos de ficheiros são disjuntos.
- Nenhum especialista corre `cmake --build` em paralelo com outro: o diretório `build/` é partilhado e as builds corrompem-se. **Uma build de cada vez** — quem precisar, espera.
- Sem commit, merge ou push sem autorização.
- Cada tarefa devolve: resultado, ficheiros, testes reais, limitações, próximo passo.

## Fila por especialista

### QA — prioridade máxima

| ID | Objetivo | Ficheiros | Estado |
|---|---|---|---|
| QA-01 | Corrigir `main_component_test.cpp`; repor baseline verdadeiro | `tests/ui/main_component_test.cpp` | **feito** (40/40 CTest, 2026-12-07) |

### AUDIO

| ID | Objetivo | Ficheiros | Depende de |
|---|---|---|---|
| AUDIO-01 | Remover alocação de heap do callback | `src/audio/AudioEngine.*` | feito (parcial) |
| AUDIO-02 | **`isPreviewBus` por id E role** no callback e na UI | `src/audio/AudioEngine.*`, `RoutingView.*` | **feito** (2026-12-07) |
| AUDIO-03 | Teste PREVIEW fora do PA por role + recusa `wasapi.default` | `tests/audio/output_routing_test.cpp` | **feito** (com AUDIO-02) |
| AUDIO-04 | Callback com try-lock (sem espera) + prepare VST fora do lock | `src/audio/AudioEngine.*` | **feito** (2026-12-07) |
| AUDIO-05 | Processar a cadeia de plugins por saída | `src/audio/AudioEngine.*`, `src/plugins/**` | **feito** (parcial: processa; falta stateXml/bypass/latência) |

`AUDIO-02` é o defeito de segurança mais concreto encontrado: o click está protegido por id **e** role; o preview só por id. Um bus com `role == "Preview"` é somado ao PA quando a rota é `dev.wasapi.default`.

### EDITOR

| ID | Objetivo | Ficheiros | Depende de |
|---|---|---|---|
| EDITOR-01 | **Formas de onda reais** a partir dos peaks do ficheiro, substituindo o stub | `src/media/**` (leitor de peaks), `src/ui/views/TimelineView.*` | — |
| EDITOR-02 | Undo/redo no `EditDocument` | `src/media/EditDocument.*` | — |
| EDITOR-03 | Trim e silêncio com comandos reais na barra | `src/media/EditDocument.*`, `TimelineView.*` | EDITOR-02 |

`EDITOR-01` é o item que a UI hoje desmente em texto ("forma ilustrativa"). Enquanto for stub, é dívida visível ao operador.

### PROJECT

| ID | Objetivo | Ficheiros | Depende de |
|---|---|---|---|
| PROJECT-01 | Snapshots com plugins e estado de bus, não só ganhos | `src/persistence/ProjectStore.*` | — |
| PROJECT-02 | Caminho de migração de `schemaVersion` com teste ida-e-volta | `src/persistence/ProjectStore.*`, testes | — |

### UI

| ID | Objetivo | Ficheiros | Depende de |
|---|---|---|---|
| UI-01 | Editor de cadeia de plugins na `RoutingView` | `src/ui/views/RoutingView.*` | AUDIO-05 (contrato) |
| UI-02 | Zoom e deslocamento na timeline | `src/ui/views/TimelineView.*` | coordenação com EDITOR |

`UI-01` e `EDITOR-*` colidem em `TimelineView.*`. Nunca em paralelo.

### SHOW

| ID | Objetivo | Ficheiros | Depende de |
|---|---|---|---|
| SHOW-01 | Semântica explícita de Stop/Pause/Resume por cue alvo vs global | `src/control/CommandDispatcher.*`, `src/cues/**` | — |
| SHOW-02 | Corrigir `docs/limitacoes.md`, que nega a existência de stop por cue | `docs/limitacoes.md` | SHOW-01 |

### SYNC — bloqueado

Nenhuma tarefa. LTC/MTC suspensos por decisão do utilizador em 2026-11-12. Não retomar sem autorização explícita.

### PLUGINS

| ID | Objetivo | Ficheiros | Depende de |
|---|---|---|---|
| PLUGINS-01 | Descoberta de plugins com escolha do utilizador (substituir "abre o primeiro que encontra") | `src/plugins/**` | AUDIO-05 |
| PLUGINS-02 | Isolamento fora de processo | `src/plugins/**` | PLUGINS-01 |

### BUILD

| ID | Objetivo | Ficheiros | Depende de |
|---|---|---|---|
| BUILD-01 | Verificar o pacote portátil contra um build real | `scripts/Package-CueDeckPortable.ps1` | QA-01 |
| BUILD-02 | CI mínimo que compile e corra CTest | `.github/workflows/**` (novo) | decisão do utilizador sobre CI |

MSI continua bloqueado por ausência de WiX. Não é tarefa de agente até o utilizador decidir instalar.

## Ordem de arranque recomendada

1. **PLUGINS** — persistir `stateXml` + bypass `enabled` na cadeia já processada.
2. (Opcional) snapshot/fila de vozes se misses de lock forem audíveis em ensaio.
3. **EDITOR-01** — formas de onda reais (dívida visível).
4. **PROJECT-01** — snapshots com plugins.
5. Restantes conforme desbloqueiam. SYNC continua bloqueado.

## Registro de colisões conhecidas

| Ficheiro | Disputado por | Regra |
|---|---|---|
| `src/ui/views/TimelineView.*` | EDITOR, UI | Só um de cada vez |
| `src/audio/AudioEngine.*` | AUDIO, PLUGINS | AUDIO primeiro |
| `src/plugins/**` | AUDIO, PLUGINS | AUDIO-05 antes de PLUGINS-01 |
| `docs/limitacoes.md` | SHOW, QA | SHOW escreve, QA verifica |
| `CMakeLists.txt` | todos, para registar testes | **Só COORD** |

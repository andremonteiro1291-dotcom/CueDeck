# Escritório de agentes — CueDeck

Ponto central de continuidade. Última atualização: **2026-11-13 01:53 UTC** (COORD).

Este diretório não substitui `docs/PROGRESS.md`, `docs/REQUIREMENTS_TRACEABILITY.md`, Git nem testes. É o mapa de quem faz o quê e onde o trabalho ficou.

## Objetivo atual

Consolidar a base de software do CueDeck antes de abrir frentes novas. A leitura do código revelou que a base tem dois riscos de tempo real que antecedem qualquer funcionalidade nova: o callback de áudio aloca memória e espera por um lock que a UI pode deter.

Prioridade imediata: **AUDIO-01** — tornar o callback de áudio seguro em tempo real. Só depois: **AUDIO-02** — processar a cadeia de plugins que o `ProjectStore` já persiste (hoje é guardada e o motor nunca a aplica).

## Estado do repositório (verificado, não assumido)

| Item | Valor |
|---|---|
| Branch | `main` |
| HEAD | `e2036dc` — *feat: persistir cadeia de plugins por saida (ProjectStore)* |
| Sincronização | 2 commits à frente de `origin/main`; nada publicado |
| Aplicação `CueDeck` | **compila** — 0 erros, 0 avisos (Release MSVC x64) |
| Testes que compilam | **35**, não 39 |
| Testes que falham a compilar | 4, todos servidos por `cuedeck_output_routing_test` |
| Schema do projeto | `schemaVersion = 1` |

⚠️ **O baseline "39/39" herdado era falso.** O binário `cuedeck_output_routing_test.exe` é de 2026-11-12 22:53:13 e o fonte `tests/ui/main_component_test.cpp` é de 23:02:29 — o CTest corria código anterior ao commit que quebrou o teste. Provado por recompilação: 26 erros. Detalhe e reprodução em [`agents/QA.md`](agents/QA.md).

## Capacidade real de retoma de chats (verificada)

A ferramenta `Task` **tem** o parâmetro `resume`, mas a retoma falha entre sessões:

```
Task(resume = "b82368c8-a39c-4263-b6bb-d2de7c0e5718")
→ Error: Subagent b82368c8-a39c-4263-b6bb-d2de7c0e5718 not found.
```

Conclusões honestas:

- A retoma funciona apenas para subagentes criados **na mesma sessão** do agente principal que os lançou.
- Os identificadores de subagentes antigos existem nos transcripts locais (`agent-transcripts/.../subagents/<uuid>.jsonl`), mas **não são retomáveis** por esta ferramenta.
- Consequência: a continuidade entre sessões assenta em `agents.json` + `agents/<ID>.md`. Isto é **recuperação de contexto**, não é o mesmo chat. Nunca será apresentado como retoma de conversa.
- Dentro desta sessão, se um especialista for lançado, o respetivo ID fica registado em `agents.json` e é reutilizado com `resume` enquanto a sessão durar.

## Especialistas e propriedade

Um único responsável por ficheiro durante cada tarefa. `COORD` é dono de `CMakeLists.txt`, `src/app/AppSession.*`, `src/app/Main.cpp`, `src/ui/MainComponent.*` e desta pasta.

| ID | Função | Estado | Ficheiro de estado |
|---|---|---|---|
| COORD | Coordenação, integração, estado | em curso | [COORD](agents/COORD.md) |
| AUDIO | Motor de áudio e dispositivos | inativo | [AUDIO](agents/AUDIO.md) |
| SHOW | Cues e operação de espetáculo | inativo | [SHOW](agents/SHOW.md) |
| SYNC | MIDI e timecode | **bloqueado** (LTC/MTC suspensos por decisão do utilizador) | [SYNC](agents/SYNC.md) |
| PLUGINS | VST3 | inativo | [PLUGINS](agents/PLUGINS.md) |
| EDITOR | Edição de áudio | inativo | [EDITOR](agents/EDITOR.md) |
| UI | Interface e experiência | inativo | [UI](agents/UI.md) |
| PROJECT | Projetos e persistência | inativo | [PROJECT](agents/PROJECT.md) |
| QA | Qualidade e validação | inativo | [QA](agents/QA.md) |
| BUILD | Compilação e distribuição | inativo | [BUILD](agents/BUILD.md) |

Registo legível por máquina: [`agents.json`](agents.json).

## Tarefas ativas

O quadro completo de tarefas, com fila por especialista, dependências e colisões de ficheiros, está em [`tasks.md`](tasks.md).

| ID | Especialista | Objetivo | Depende de | Estado |
|---|---|---|---|---|
| QA-01 | QA | Corrigir `tests/ui/main_component_test.cpp` para a estrutura actual e repor um baseline verdadeiro | nenhuma | **em curso** |
| MAP-01 | EXPLORE | Mapear 8 áreas do código com evidência ficheiro:linha | nenhuma | **em curso** |
| AUDIO-02 | AUDIO | `isPreviewBus` por id **e** role, como já existe para click — defeito de segurança | nenhuma | a seguir |
| EDITOR-01 | EDITOR | Formas de onda reais a partir dos peaks do ficheiro | nenhuma | a seguir |
| AUDIO-04 | AUDIO | Remover a espera do callback pelo lock da UI | AUDIO-01 | em espera |
| AUDIO-05 | AUDIO | Processar a cadeia de plugins por saída | AUDIO-04 | em espera |
| UI-01 | UI | Editor de cadeia de plugins na RoutingView | AUDIO-05 | em espera |

Nenhum especialista é lançado sem tarefa concreta. `SYNC` permanece bloqueado por decisão do utilizador.

## Regra de build

O diretório `build/` é partilhado. **Uma compilação de cada vez.** Dois agentes a compilar em paralelo corrompem o build e produzem falhas que não existem no código.

## Bloqueios reais

1. **QA / baseline** — `tests/ui/main_component_test.cpp` não compila desde `1892226`. Enquanto não for corrigido, qualquer contagem de testes do projeto está inflacionada. É o bloqueio mais urgente porque esconde regressões.
2. **SYNC** — LTC/MTC suspensos por decisão explícita do utilizador (2026-11-12). Não é um defeito; é uma decisão. Não retomar sem autorização.
3. **BUILD** — MSI exige WiX Toolset no PATH. Sem isso, `Build-CueDeckMsi.ps1` sai com código 2. O caminho suportado é o pacote portátil.
4. **AUDIO-01 (parcial)** — a alocação de heap no callback foi eliminada, mas o callback ainda espera por um `lock` que a UI pode deter. Remover isso exige redesenho do caminho de dados, não um patch local.

## Próxima ação

Entregar **AUDIO-01** ao especialista AUDIO com critérios de aceitação fechados:

- Eliminar a alocação de `juce::AudioBuffer` dentro de `audioDeviceIOCallbackWithContext`, usando buffers de trabalho pré-alocados em `prepare`/`prepareToPlay`.
- Remover o caminho de espera do callback por um `lock` que a UI possa deter (leitura de estado preparado em snapshot, ou secção crítica com duração garantida).
- Não alterar comportamento audível: os mesmos testes de roteamento, envios e fades têm de continuar verdes.
- Teste proporcional que prove a ausência de alocação no callback, não apenas ausência de crash.
- Build Release e CTest completos no fim, com resultado registado em `docs/office/agents/AUDIO.md`.

Depois de AUDIO-01 aceite, entregar **AUDIO-02** (processamento da cadeia de plugins), que é o que dá sentido ao trabalho de persistência do commit `e2036dc` e ao futuro editor na `RoutingView`.

## Como retomar numa sessão nova

1. Ler este ficheiro.
2. Ler apenas o `agents/<ID>.md` do especialista envolvido e dos que partilham ficheiros.
3. Verificar `git log -1`, `git status` e correr CTest antes de assumir que o baseline se mantém.
4. Se `docs/office` contradizer o código, **o código manda**: corrigir este ficheiro.

## Regras que não se negociam

- Não inventar identificadores de sessão nem afirmar retomas que não aconteceram.
- Não guardar credenciais, tokens, transcrições completas ou raciocínio interno.
- Não fazer commit, merge, push ou force push sem autorização aplicável.
- Não declarar concluído aquilo que a secção 7 do pedido proíbe (ASIO, VST3 real, timecode físico, routing real, formas de onda reais, 128 vozes, multi-interface estável, build Windows).
- `PANIC` exige rearme explícito. `CLICK` e `PREVIEW` nunca chegam ao PA por omissão.

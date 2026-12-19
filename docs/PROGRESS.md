# PROGRESS — CueDeck

Lista de bugs ditados (corrigir um a um): [bugs.md](bugs.md).  
Plano de correção: [plan.md](plan.md).

## Checkpoint — 2026-12-19 (release v0.9.4)

- **Pedido:** enviar a 0.9.4 ao GitHub com todo o trabalho local desde `v0.9.3`.
- **Versão:** fallback CMake/scripts `0.9.4`; tag prevista `v0.9.4`.
- **Docs:** README, `docs/licenses.md`, `third_party/THIRD_PARTY_UI_LICENSES.md`, `third_party/README.md`.
- **Schema de projecto:** inalterado (schema 2).
- **Dependências:** sem alterações (JUCE 9.0.5, libebur128 v1.2.6, ZL, Frequalizer, ff_meters, qrcodegen).
- **Failover P0:** fontes em `src/failover/` versionadas; ainda **não** ligadas ao CMake nem ao EXE.
- **Encoding:** `Test-CueDeckEncoding.ps1` OK (205 ficheiros).
- **Build Release:** `BUILD_EXIT=0`; `CueDeck.exe` 9 961 984 bytes (12:04:50); versão CMake `0.9.4`.
- **CTest:** **53/53** PASSED (`ctest --preset windows-msvc-release --output-on-failure`, exit 0).
- **Pacotes:** `dist/CueDeck-0.9.4-x64.msi` (14 229 504 bytes) e `dist/CueDeck-0.9.4-windows-x64-portable.zip` (22 067 290 bytes).

## Checkpoint — 2026-12-18 (lote · ponto 9 pads + pré-definições cues)

- **Ponto 9:** grelha **3×3** (9/página, `PadBank::kPadsPerPage`); separador cinzento em `paintOverChildren` na folga do layout (já não por baixo dos pads); células encolhem com a janela; abas em `Viewport` com **arrastar horizontal** (scroll da faixa + swipe para mudar de página).
- **Pré-definições cues (Geral):** `setCueDefaults` usa `UiRefreshGuard` (já não repõe combo/toggle a 15 Hz); `commitCueDefaults` ao vivo; editores estilizados; `applyNewCueDefaults` reforça `gainDb`/fades/transition.
- **Regra permanente:** ditado completo → só corrigir com autorização → um build no fim (`.cursor/rules/andre-ditar-bugs.mdc`, `AGENTS.md`).
- **Build Release:** `BUILD_EXIT=0`; testes `pads_inspector` + `ui_refresh_guard` OK; EXE aberto para o André testar (app não estava a correr — sem fecho prévio).

## Checkpoint — 2026-12-18 (toast definições visível)

- **Sintoma:** ao mudar IP (ou outras defs) não aparecia «Configuração guardada com sucesso».
- **Causa:** (1) caminhos Remoto (IP/ligar servidor) só escreviam `lastStatus` na barra inferior cinzenta, sem `flashSavedStatus`; (2) a barra é fácil de não notar.
- **Correcção:** toast flutuante accent no topo do conteúdo (`savedToast`) + `flashSavedStatus` no bind IP, toggle HTTP, autosave, ingest, cores e commits draft. `BUILD_EXIT=0`.

## Checkpoint — 2026-12-18 (lista 12 pontos · Release)

- **Build:** `BUILD_EXIT=0`; BinaryData regenerado; EXE actualizado.
- **1 HTTP por omissão:** `AppPreferences.remoteControlEnabled=true`; arranque auto em `MainComponent`.
- **2 Toast:** `refreshAll` já não sobrescreve «Configuração guardada com sucesso» enquanto `savedFlashRemainSec>0`.
- **3 Partilha QR:** Copiar / Email / WhatsApp (remoto + produção) em Definições → Remoto.
- **4 Enviar mensagens:** botões «Enviar» (sem auto-envio ao escrever).
- **5/6:** sem alteração (aviso fim nas defs fica; cronómetro ensaio OK).
- **7 Biblioteca pads:** toggle visível; layout empilhado reserva mais espaço à grelha; `showView` continua a abrir a biblioteca.
- **8 Pads no remoto:** separador Pads + `trigger_pad` / `release_pad` + `pads[]` no `api/state`.
- **9 Responsividade pads:** grelha 3×3, separador em `paintOverChildren`, pads responsivos, abas com scroll/swipe (ver checkpoint «ponto 9» no topo).
- **10 Volume pad:** `gainDb` em `PadDefinition` + UI + persistência no projecto.
- **11/12 Pré-definições cues:** Definições → Geral (entrada, fade in/out, ganho, loop); aplicadas em `insertBlankAudioCue*`.

## Pendente — lista do André (histórico / follow-ups)

Pontos 1–12 tratados no checkpoint acima. Follow-ups possíveis após teste do André (polimento UX toast dedicado, partilha QR nativa Windows, páginas de pad no remoto, etc.).

## Checkpoint — 2026-12-18 (Release · pacote produção + remoto)

- **Build Release:** `BUILD_EXIT=0` (`cmake --build --preset windows-msvc-release --config Release -- /m:1`).
- **EXE:** `CueDeck_artefacts/Release/CueDeck.exe` ~9,5 MB, mtime 03:59:08; BinaryData `CueDeckRemoteUi` regenerado (6 ficheiros: remote + production).
- **Arranque:** PID 12712, `Responding=True`, sem crash nos primeiros 4 s.
- **Inclui:** aviso «A terminar · próxima a seguir»; pulso 10/6/3 s; cronómetro Ensaio+Espetáculo (1.º GO UI/MIDI/remoto); mensagens produção + `prefsRevision`; `/production` público + QR; mixer dB; pads+biblioteca; auto-apply/toast definições.

## Checkpoint — 2026-12-18 (produção · cronómetro não arrancava)

- **Sintoma:** página `/production` — cue a tocar, cronómetro parado em `0:00` (`showStopwatch` vazio / `showStopwatchActive` falso).
- **API/JS OK:** `RemoteControlApi` envia `showStopwatch` + `showStopwatchActive`; `production.js` renderiza quando activos. O payload só reflectia o que `MainComponent` escrevia em `remoteShowStopwatch`.
- **Causa raiz:** o relógio só arrancava em `MainComponent::onGo` (botão GO da app). GO remoto (`handleRemoteCommand` → `Command::Go`), MIDI/MSC e o ramo `refreshAll` em Espetáculo sem `showStopwatchStarted` **limpavam** `remoteShowStopwatch` — a cue tocava sem nunca iniciar o contador.
- **Correcção (só fontes; sem build — André a testar o EXE actual):**
  - Estado do cronómetro em `AppSession`; `syncShowStopwatch()` detecta `lastPlayGeneration` a subir (1.º GO aceite por qualquer via).
  - Conta em **Ensaio e Espetáculo**; troca de modo não reinicia nem para.
  - `tick` + `refreshAll` sincronizam; TopBar pausa/reset delegam na sessão.
- **Validação:** pendente de rebuild quando o André pedir.

## Checkpoint — 2026-12-18 (Release · produção pública + BinaryData)

- **Estado:** o todo de polling/prefs estava **parado** (código parcial); fechado + CMake `production.*` no `CueDeckRemoteUi`.
- **Build Release:** `BUILD_EXIT=0` (`CueDeck.exe` 03:52:29, ~9,9 MB). BinaryData regenerado (6 ficheiros UI remota).
- **Arranque:** PID 1976, `Responding=True`, sem crash nos primeiros 4 s.
- **Produção:** `/production` + `/api/production` sem token; QR público; polling 500 ms + `prefsRevision`; cronómetro + mensagens configuráveis.

## Checkpoint — 2026-12-18 (produção · mensagem configurável)

- **Definições → Remoto:** campos «Mensagem na página de produção» (`productionPageMessage`) e «Aviso de fim de cue» (`productionEndingWarnText`) em `AppPreferences`.
- **API** `api/production`: `pageMessage` + `endingWarnMessage` (omissão pt-PT: «A terminar · próxima a seguir»).
- **UI web:** banner de nota da equipa sempre visível se preenchido; banner de fim com pulso a partir de ~10 s (fases 10 / 6 / 3).
- **Fontes só** (Release em curso; BinaryData/`/production` público ainda por fechar no link).

## Checkpoint — 2026-12-18 (pads · biblioteca invisível + layout responsivo)

- **Sintoma:** na vista Pads a biblioteca de áudio não aparecia → impossível arrastar/atribuir media aos pads.
- **Causa:** `MainComponent::resized` só chamava `layoutCuesWorkspace` na vista Cues; em qualquer outra vista fazia `cueLibrary.setVisible(false)`. `showView` também ligava a biblioteca só a `view == Cues`. Menu Painéis → Biblioteca só activo em Cues. **Não** relacionado com alterações recentes em `AppSession.cpp`.
- **Correcção (só fontes; sem build — EXE em uso):**
  - `layoutPadsWorkspace`: biblioteca lateral + divisor redimensionável; ao entrar em Pads força `libraryOpen`.
  - Layout responsivo Cues/Pads: se a largura for estreita (`<960` / `<820`), a biblioteca empilha por cima (altura `libraryHeight`); divisor vertical/horizontal conforme o modo.
  - Inspetor em Cues: se `<640` empilha por baixo sem sobrepor a lista.
  - `PadsView`: em largura `<640` empilha «Em reprodução» + config por baixo da grelha; grelha com células ≥1 px.
  - Persistência: `libraryHeight` em `UiWindowState`.
- **Validação:** pendente de rebuild quando o `CueDeck.exe` deixar de bloquear o link.

## Checkpoint — 2026-12-18 (remoto · lista de cues no telemóvel)

- **Sintoma:** cues visíveis na app, ausentes no remoto (porta 8765).
- **Causa:** `remote.css` punha `.list-panel { display: none }` e só reativava a lista dentro de `@media (min-width: 851px)`. No telemóvel o tab Cues também ficava invisível (`.tab-cues .list-panel` estava dentro do media query).
- **API / scheduler:** `api/state` (até 40 cues) e `api/cues` via `buildRemoteCatalogPage` OK — não era falta de dados no CueScheduler.
- **Correcção:** `.tab-cues .list-panel { display: block }` no CSS base; tablet continua a mostrar a lista também no tab Operação.

## Checkpoint — 2026-12-18 (crash arranque Release · ODR CueDefinition)

- **Sintoma:** `CueDeck.exe` Release abria ~1 s e caía com diálogo de crash grave; minidump `ACCESS_VIOLATION` (0xC0000005), `RCX=0` em `strlen` via `juce::String::operator==`.
- **Stack:** `AppSession::initialise` → `CueScheduler::setCues` (comparação `cue.id == keepSelectionId`) → `ucrtbase`.
- **Causa raiz:** build incremental incompleta após `CueDefinition` crescer (`normalizeOffsetDb`, `entryDelaySec`). O `vector<CueDefinition>` no exe usava stride **0x140**, mas `CueScheduler.obj` (16/12) ainda compilava loops com sizeof **0x138**. Iteração desalinhada lia lixo como ponteiro de `juce::String` → nullptr → AV. **Não** era o código remoto em si no caminho de arranque (remoto só sobe com `startRemoteControl`).
- **Correcção:** rebuild Release completo (forçar recompilação de TUs stale); higiene em `CueScheduler` (`selection`/`standby` = −1; só re-match IDs se `keep*Id` não vazio).
- **Validação:** arranque limpo + remoto (ver abaixo / logs).

## Checkpoint — 2026-03-18 (UI remota web · Fase 4)

- **UI:** `src/remote/web/{index.html,remote.css,remote.js}` embutidos via `CueDeckRemoteUi` (BinaryData); Operação / Cues / Mixer; telemóvel + tablet (≥851 px).
- **API:** `protocolVersion` 2, `sessionId`, revisões projecto/standby/catálogo, `api/cues` paginado; vozes com `instanceId`/pausa/loop/duração; `prepare_cue`, `resume`, dedupe `commandId`; ganho −60…+12 validado.
- **Segurança:** sem CORS aberto; `Referrer-Policy: no-referrer`; Cache-Control no-store; token `/r/<token>/` preservado.
- **Pausa:** selectiva (`pauseAllCapturingIds` + `resumeCueIds`); GO com `expectedStandbyId`.
- **Build Release completo:** **EXIT=0** (`CueDeck.exe` em `build/windows-msvc-release/CueDeck_artefacts/Release/`). Pronto para abrir Remoto no browser.
- **Diagnóstico dos 3 vermelhos (causa raiz):**
  1. **`show_counters`:** `formatShowClock(84.4)` → `1:24.4` (décimos em `TimeFormat`); teste esperava `1:24`. **Corrigido** (expectativa + caso inteiro `84.0` → `1:24`).
  2. **`output_routing` / `vst3` (1.ª falha, exit 3/5):** callback em silêncio — `scratchReady==false` porque o harness só punha `primaryDeviceOpen`. **Corrigido:** `ensureScratchCapacity` em `AudioEngineTestAccess::initialise`. `vst3_output_chain` passou depois.
  3. **`output_routing` (exit 12):** `mag0=0.0502408` — fixture `renderSineWav` usa amplitude **0.2**, não 1.0; com voice×send −6×−6 dB o pico correcto é ≈0.0502, e o limiar 0.09 era para seno unitário. **Corrigido** (limiar 0.04–0.07). Os 4 testes (`show_counters`, `remote_token`, `output_routing`, `vst3_output_chain`) passam.
- **Regra permanente de qualidade:** Memory MCP `CueDeck Quality — Testes e Shell`; `AGENTS.md`; `.cursor/rules/qualidade-testes-shell.mdc`.
- **CTest final:** **53/53** PASSED (`ctest --preset windows-msvc-release`, exit 0). Build Release EXIT=0.
- **Harness visual:** `tests/web/remote_ui_harness.html`. **Por fazer:** capturas vs PNG; ensaio QR/LAN físico.

## Checkpoint — 2026-12-16 (#2 pads ↔ biblioteca)

- Drop Biblioteca→pad; menu direito; meia-aba (nome/modo/loop); assign/import/clear; `loop` no JSON.
- **Seguinte:** #5 mixer → #3 janela pads → #9 MIDI (#14 adiado).

## Checkpoint — 2026-12-16 (#4 biblioteca UX)

- **#4:** barra + menu contexto; importar pasta; substituir; copiar caminho; propriedades; lote; i18n. Validado.


## Checkpoint — 2026-12-16 (validação lista bugs)

- **Validados:** #1, #8, #10, #12, #13, #17–21 (IN/OUT, prefetch UI, entrada + TIME).
- **#4** implementado (em validação).

## Checkpoint — 2026-12-16 (entrada TIME)

- **TIME:** quarto modo de entrada (`Time` + `entryDelaySec`); 0 s ≡ Continue; GO manual cancela wait.
- UI: combo Entrada + campo «Tempo de entrada»; coluna lista `TIME 0:02`.
- Motor: `armNextEntryAfterFire` + `entryDelayArms` / `armWait`; limpeza em Stop/Panic.
- Testes: `cue_entry_time`, `scheduler_wait` (TIME), `project_roundtrip` (persistência).
- Build Release OK (`CueDeck.exe`).

## Checkpoint — 2026-12-15 (#6 analisar + onda editável)

- **Analisar áudio:** diálogo async aplica `updateSelectedCueGainFade` para −23 LUFS (região), undo e ganho ao vivo.
- **Onda nos Detalhes:** arrasto início/fim; «Ouvir região» no `bus.preview`.
- **Editar áudio:** botão «Ouvir» pré-escuta a selecção.
- **Build:** Release OK.

## Checkpoint — 2026-12-15 (#13 + P1 parcial)

- **#13 renumeração:** `ProjectStore::renumberCuesSequential` após `moveCue` / `moveCueToIndex`; Ctrl+R.
- **P1 parcial (#6):** título «Detalhes da cue»; playhead na onda; tempos/barra maiores.
- **Não incluído ainda:** resto de #6 (menu, Repetir, cue inactiva), #7 cor de linha, #14 MIDI out.
- **Build:** Release OK (`CueDeck.exe`).

## Checkpoint — 2026-12-15 (P0 em validação)

- **#1 drag biblioteca:** opção B — criar entre linhas/vazio; atribuir sobre a linha com highlight (`CuesView` + `insertBlankAudioCueAt`).
- **#12 tooltips Nova cue:** itens do menu com `PopupMenu::CustomComponent` + tooltip.
- **Build:** Release OK. Aguarda validação manual antes da P1.

## Checkpoint — 2026-12-12 (release v0.9.3)

- **Release:** tag `v0.9.3` — MSI + portátil no GitHub; docs/licenças actualizados.
- **Inclui:** BCAD (limiter/LUFS, Now Playing, prefetch, failover MVP); QR/colunas/undo; fix crash Reproduzir (`TimeSliceThread`).

## Checkpoint — 2026-12-12 (crash Reproduzir + TimeSliceThread)

- **Causa:** `AudioTransportSource::setSource` com `readAhead > 0` e thread nulo → crash no `BufferingAudioSource` ao reproduzir (ex. MP3 com prefetch warm).
- **Fix:** `transportReadAheadThread` no `AudioEngine`; start no play; `stopThread` só no `shutdown` após libertar vozes.
- **Validação:** Release rebuild; reprodução MP3 confirmada pelo utilizador.

## Checkpoint — 2026-12-12 (BCAD longa)

- **B:** limitador pós-fader + ZL opcional; LUFS M/S/I + TP live no mixer; TestTone com canal/rampas.
- **C:** TransportBar 3 linhas (pausa/parar/ganho); avisos 30/10/5; AUTO/off-screen; contadores sem décimas.
- **A:** `AudioPrefetchService` worker + decode warm + read-ahead no GO.
- **D:** TCP failover MVP Principal/Reserva (mirror GO/Stop/PANIC) + UI Remoto.
- **Validação:** Release OK; `ctest` completo verde.

## Checkpoint — 2026-12-12 (QR / colunas / undo / UI operação)

- **QR remoto:** `refreshSettingsHeavy("remoto")` ao ligar/desligar/IP/token; hint se URL/QR inválidos.
- **Colunas lista:** handles no header + `list-columns.json` em AppData.
- **Undo estrutural:** `ProjectUndoStack` (Ctrl+Z/Y); bloqueado em Espetáculo; não desfaz transporte; teste `project_undo_stack`.
- **Editor áudio:** onda com peaks async, selecção por arrasto, zoom com roda.
- **Remoto HTML:** lista `voices[]` (nome/decorrido/restante) + `showStopwatch`.
- **Tom de teste:** Definições→Áudio (sine/rosa, ganho baixo) → master em Ensaio; Stop All / PANIC / Espetáculo interrompem.
- **Validação:** Release build OK; `ctest` **48/48**.

## Checkpoint — 2026-12-12 (plano Cursor fases 1–8)

- **Build:** Release MSVC OK (`CueDeck` + suite de testes).
- **Fase 1:** `ActionCatalog` + `KeyBindingStore` + Definições→Atalhos; Play ≠ GO; pausa geral selectiva; teste `keybindings`.
- **Fase 2:** editor não destrutivo + `AudioEditCache` + export WAV 24-bit; teste `audio_edit_ops`.
- **Fase 3:** `stopPreviousOnGo` + crossfade coordenado; teste `go_crossfade`.
- **Fase 5:** debounce GO 250 ms; cues `enabled`; pads com 4 modos; prefetch; marcas; CorrectLastGo; teste `scheduler_eligible`.
- **Fase 6–7:** contadores/NowPlaying; cronómetro Espetáculo; cadeado/CPU hint; LUFS estimativa; failover stub (`failover_event`).
- **Fase 8:** remoto com vozes + `showStopwatch`; `TestToneGenerator` / limiter flag (UI completa de 8B parcial).
- **Não commitado** (sem pedido de commit).

## Checkpoint — 2026-12-07 (COORD)

- **Baseline:** `ctest -C Release` → **40/40** (revalidado após AUDIO-04).
- **AUDIO-04:** callback com `ScopedTryLock` (silêncio + `audioLockMissCount` se o lock estiver ocupado); `setBuses` prepara VST3 fora do lock e publica com swap breve; `output_routing` cobre o miss.
- **VST3 por saída:** processa áudio; falta `stateXml`/bypass, latência, OOP.
- **AUDIO-02:** PREVIEW/CLICK por id+role.
- **Não commitado** (aguardar autorização). HEAD: `e2036dc` + working tree.
- **Próximo:** persistência de estado VST3 (`stateXml` / `enabled`). SYNC suspenso.

## Correção de baseline — 2026-11-13

**O baseline de testes do CueDeck estava inflacionado.** As entradas abaixo que afirmam "39/39 CTests aprovados" não correspondiam ao código: o executável `cuedeck_output_routing_test` (que serve `output_routing`, `cue_interaction`, `pads_inspector` e `main_component_check`) não recompilava desde o commit `1892226` (*UI: TopBar + TransportBar refactor*). O CTest corria um binário de 2026-11-12 22:53 contra fontes de 23:02.

- Recompilar esse alvo: **26 erros** de compilação.
- Baseline real: **35** testes compilam, não 39.
- Causa: `main_component_test.cpp` acede a `mc.goButton` e companhia, que passaram a viver dentro de `TransportBar`.
- A aplicação `CueDeck` compila normalmente: 0 erros, 0 avisos.

Até a correção estar concluída, nenhuma contagem de testes deste ficheiro deve ser tratada como prova. O acompanhamento vive em `docs/office/agents/QA.md`.

## Revisão da operação de cues — 2026-11-12

- Validação desta revisão: build Release MSVC concluído, **39/39 CTests aprovados**, captura dos componentes reais inspecionada. Janela completa e hardware continuam sujeitos a validação interativa.
- Vista principal simplificada: lista e inspetor por defeito; Biblioteca/Mixer/Em reprodução no menu Painéis. Layout local v2, com Repor layout.
- Clicar em qualquer coluna seleciona apenas, em todos os modos. Preparar GO/Enter define a próxima cue. Seleção, standby e reprodução têm sinais distintos; o timer não reconstrói a lista nem salta para a standby.
- Menu Editar reúne renomear, duplicar, mover e eliminar; F2 renomeia. Controlos de reprodução da seleção no rodapé da lista.
- Inspetor dividido em Geral, Áudio, Saídas e Notas. Edição de texto confirma ao perder foco antes de mudar de cue; navegação do inspetor regressa ao topo ao trocar de cue/separador.
    10|- CueScheduler preserva seleção e standby por ID ao editar/reordenar. Corrigidos avisos de ficheiro falsos em Snapshot/MIDI e conversão UTF-8 dos textos visuais alterados.
- Teste cue_interaction cobre seleção sem disparo/preparação implícita, refresh, reordenação, pesquisa, Ctrl+N numa lista vazia, separadores e confirmação de nome. Captura de componentes reais: build/ui-preview/cues-workspace.png. LTC/MTC continuam suspensos.

## Sessão Codex — 2026-11-12

- **Decisão do utilizador:** desenvolvimento LTC/MTC suspenso até novo pedido explícito. Receção MTC ignorada, relógio parado, criação/execução de cues Timecode bloqueada e interface identificada como desativada. Código e dados anteriores preservados.
- Biblioteca: importação múltipla e por arrastar ficheiros; criação de cue e atribuição à cue selecionada.
- Cues: botões Nova cue, Renomear, Duplicar, Reproduzir, Pausar/Retomar, Parar e Repetir. Edição estrutural bloqueada em Espetáculo.
- Painéis Biblioteca/Inspetor/Mixer configuráveis por divisórias, com visibilidade e dimensões guardadas localmente. Painel Em reprodução com scroll e tempos relativos à região; identificação por ID.
- Saídas: nomes, endpoint principal/secundário e canais configuráveis; vários envios por cue com níveis independentes, renderizados a partir de uma única voz. Compatibilidade com níveis absolutos já guardados; configuração persistida no JSON existente.
    20|- Teste output_routing: áudio renderizado em memória, múltiplos canais/envios, ganhos, IDs com nomes iguais, pausa, repetição, paragem individual e suspensão de Timecode. project_roundtrip alargado para saídas personalizadas. offline_render usa agora um ficheiro temporário e preserva o WAV local.
- Validação desta sessão: build Release MSVC concluído e **39/39 CTests aprovados**, incluindo app_smoke e output_routing. Executável: build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe. WAV local preservado (SHA-256 inalterado durante a sessão).
- Hardware e interface visual interativa exigem validação pelo operador. A saída secundária mantém o limite de dois canais e ASRC parcial.

## Registo anterior

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `d1e8b2f` — SettingsView tooltips (sampleRate/buffer/stopFade/midi/masterRecord/apply) + main_component_check + docs sincronizados · **39/39** CTest.

Build Release. Sem certificação de hardware. MSI exit 2 sem WiX.

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

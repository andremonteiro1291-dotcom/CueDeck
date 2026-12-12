# PROGRESS — CueDeck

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
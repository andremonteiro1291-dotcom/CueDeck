# REQUIREMENTS_TRACEABILITY — CueDeck

> **Baseline (2026-12-07):** `ctest -C Release` → **40/40** com binários recompilados. Contagens anteriores neste ficheiro ("39/39", etc.) são históricas. VST3 host por master bus: IAudioProcessor + teste real; IComponent state/bypass host feitos; falta compensação de latency entre buses e host OOP. PREVIEW/CLICK: id+role no motor.

**Revisão UX:** lista uniforme, preparação GO explícita, seleção persistente por ID, inspetor com separadores e confirmação síncrona de texto. Evidência: `cue_interaction`, `scheduler_standby` e captura inspecionada em `build/ui-preview/cues-workspace.png`. Build Release e 37/37 CTests aprovados; janela completa por validar interativamente. LTC/MTC mantêm-se suspensos.

## Atualização Codex — 2026-11-12

| Requisito | Evidência | Estado atual |
| --- | --- | --- |
| Suspender LTC/MTC até novo pedido | AppSession ignora MTC e não avança TC; dispatcher bloqueia Timecode; UI desativada; output_routing verifica bloqueio | suspenso por decisão do utilizador; algoritmos anteriores preservados |
| Biblioteca com importação e criação de cues | CueLibraryPanel + AppSession; importação múltipla/arrastar/atribuir/criar | implementado; interação visual por validar |
| Botões de criação, nome, duplicação e transporte por cue | CuesView + MainComponent; output_routing cobre pausa/repetição/paragem individual e nomes iguais | implementado; interação visual por validar |
| Painéis configuráveis e reprodução atual separada da standby | divisórias + preferências locais; NowPlayingPanel com scroll e snapshots por ID | implementado; interação visual por validar |
| Saídas configuráveis e múltiplos envios reais | AudioEngine, RoutingView, CueInspector; output_routing e project_roundtrip | software validado; hardware pendente; secundário estéreo |
| Preservar media local ao testar | offline_render usa TemporaryFile | validado; SHA-256 do WAV local inalterado |

Validação: build Release MSVC e 36/36 CTests aprovados. A tabela histórica abaixo não autoriza retomar LTC/MTC.

## Registo anterior

Mapa requisito → módulo → teste → estado → evidência. Actualizado na sessão overnight de 2026-11-12. Estados: `feito`, `parcial`, `pendente`. Nenhum requisito obrigatório fica só num TODO sem linha aqui.

| Requisito (prompt) | Módulo | Teste / evidência | Estado |
| --- | --- | --- | --- |
| App abre, reproduz WAV, guarda/reabre projecto | `AppSession`, `ProjectStore`, `AudioEngine` | `app_smoke`, `project_roundtrip`, `offline_render` | feito |
| Scheduler GO / standby / Panic+Rearmar | `CueScheduler`, `CommandDispatcher`, `AudioEngine` | `scheduler_go`, `scheduler_standby` | feito |
| Group paralelo/sequencial + AutoFollow | `CueScheduler`, `ProjectStore.childCueIds` | `scheduler_group` | feito |
| Wait + Auto-continua (áudio thread) | `CueScheduler`, `AudioEngine.armWait` | `scheduler_wait` | feito |
| Playlist sequencial | `CueScheduler`, dispatcher | `scheduler_playlist` | feito |
| Duas interfaces sem fallback silencioso | `AudioEngine` secondary + routing | `devices_no_silent_fallback` | parcial (secundária + política; ASRC parcial) |
| ASRC / deriva entre relógios | `AsrcOccupancyController` + `AsrcLinearResampler` | `asrc_occupancy`, `asrc_linear` | parcial (linear ≤2 frames/bloco; sem ensaio de duas placas) |
| Pool de vozes honesto (16 até perfil) | `AudioEngine` `CUEDECK_MAX_VOICES` | `voice_pool_limit`; script `Run-VoiceLoadProfile.ps1` | parcial (tecto 16; 128 não medido) |
| 32 masters / medidores | `AudioEngine` meters | UI Mixer; slots 32 | parcial (slots; escala 128×32 não medida) |
| Editor não destrutivo no JSON | `EditDocument`, `ProjectStore.editor` | `project_roundtrip` | feito |
| Preflight não modal | `PreflightService`, `SettingsView` | UI Definições; avisos MIDI/áudio | feito |
| Gravação de masters | `MasterRecorder` | UI Definições; não inclui preview/click | feito |
| MIDI Note On → GO/Stop/Panic/Pause | `MidiCommandRouter`, `AppSession` | `midi_router` | feito |
| Escolha de porta MIDI sem fallback | `AppSession`, `ProjectStore.midiInput*` | `project_roundtrip` (persistência); preflight | feito |
| MIDI Learn / feedback / Clock / MSC / MMC | Learn + Clock IN/OUT + feedback GO + MSC Sound + MMC | `midi_router`, `midi_clock`, `midi_clock_out`, `midi_loop_guard`, `msc_decoder`, `mmc_decoder` | parcial (MSC Sound GO/STOP/RESUME + Q_number + Q_list vazio/`1`; Lighting/All-types/Q_path recusados; MMC STOP/PAUSE/PLAY=resumeAll; LOCATE recusado; sem multi-list/shuttle) |
| Impedir suspensão em espetáculo | `WindowsSleepGuard` | modo Espetáculo | feito (Windows; no-op noutros) |
| Projectos recentes | `RecentProjectsStore` | `recent_projects` | feito (preferências da máquina) |
| Export diagnóstico local | `DiagnosticExport` | `diagnostic_export` | feito (caminho, VST probe, ASRC counters, TC lock; sem telemetria) |
| Notas por cue | `CueDefinition.notes` + inspector + filtro + TSV | `project_roundtrip` | feito |
| ClipRegion helpers | `ClipRegion` | `clip_region` | feito |
| EditDocument split / roundtrip | `EditDocument` | `edit_document` | feito |
| TimecodeClock interno + lock | `TimecodeClock` | `timecode_clock` | feito (LOCK só via LTC fixture; sem HW) |
| Mapa MIDI TSV | `AppSession::exportMidiMap` | UI / clipboard | feito (ordenado; cabeçalho IN/OUT) |
| Transporte teclado Stop | `MainComponent` Ctrl+. | UI + tooltips | feito |
| Path traversal media | `PathSafety` + import/resolve | `path_safety` | feito (rejeita `..`, absoluto, trailing `/`) |
| Preflight media em falta | `PreflightService` | códigos `media.missing` / `media.unsafe-path` | feito |
| Religar media | `MediaRelinker` | `media_relinker` | feito (por nome de ficheiro) |
| Pacote portátil + relatório media | `Package-CueDeckPortable` + `Write-PortableMediaReport` | `media-report.md` no dist | feito |
| Pacote fonte reprodutível | `Write-ReproSourceManifest.ps1` | manifesto em `dist/` | parcial (manifesto; sem tarball completo) |
| Falha do dispositivo PA sem fallback | `AudioEngine.audioDeviceStopped` | preflight `device.primary-down` | parcial (isolado; sem ensaio de hardware) |
| LTC ciclo sintético | `TimecodeClock` / fixtures | `ltc_roundtrip`, `ltc_rates` | parcial (sintético; hardware pendente) |
| MTC / LTC físico IN/OUT | `MtcQuarterFrameDecoder` + `renderLtcAudioFrame` | `mtc_quarter_frame`, `ltc_roundtrip` | parcial (IN sintético; OUT = fixture áudio; hardware/bus TC pendente) |
| VST3 host probe honesto | `PluginHostController` / `PluginHostProbe` | `vst3_probe_honest` (`outOfProcessHosting=false`) | parcial (host em processo; IConnectionPoint OOP pendente) |
| Stems cursor comum | dispatcher recusa Stems no GO | mensagem de erro | parcial (recusa honesta; cursor real pendente) |
| Instalador / portátil Windows | `Package-CueDeckPortable.ps1` + `packaging/CueDeck.wxs` | `Build-CueDeckMsi.ps1` (exit 2 sem WiX) | parcial (`.wxs` escrito; MSI só com WiX; assinatura pendente) |
| Manual do operador | `docs/manual-operador.md` | pacote portátil | parcial (overnight; sem certificação HW) |
| Lista honesta de limitações | `docs/limitacoes.md` | pacote portátil (LEIA-ME) | feito |
| Ensaio de carga 4 h / 128 vozes | script de relatório | `Run-VoiceLoadProfile.ps1 -RunPoolTest` | pendente (modelo + pool test; sem medição 4 h) |
| Guardar atómico + backups | `ProjectStore::saveToFile` / `restoreFromLatestBackup` | `project_roundtrip` | feito |
| Autosave em background | `MainComponent::timerCallback` (~30 s) | comportamento UI | feito (desligado em Espetáculo) |
| Perda do relógio principal | `PrimaryClockLossPolicy` + timeout MTC | `primary_clock_loss` | feito (política; hardware pendente) |
| Modo Espetáculo bloqueia edição perigosa | `AppSession` + UI | removeCue/rename/grupos/região/duração/saída/timeline/media/devices/snapshot/Aplicar Config | parcial (faders/mute/solo ao vivo sem dirty; refresh do Mixer lê o motor; sync JSON à saída; avisos Mixer/Routing/Biblioteca) |
| Modo Ensaio salta secções | `MainComponent` onCueSelected | select+armStandby só em Ensaio | feito (sem alterar JSON) |
| Atalhos de preparação na lista | `CuesView` KeyListener | Delete/Ctrl+D/N/W/M/T/R/G/L, Ctrl+Shift+A/X/G/S/F/M/C, Alt+↑↓, Ctrl+F filtro, Ctrl+J standby | feito (bloqueados em Espetáculo via AppSession) |
| Filtro da lista de cues | `CuesView` TextEditor + `visibleRows` | Ctrl+F / Esc; standby/GO usam índice real | feito |
| Folha de cues TSV | `AppSession::exportCueSheet` | Definições → Geral / Ctrl+E; Documentos/CueDeck + clipboard | feito |
| Copiar caminho do projecto | `SettingsView` + clipboard | Definições → Geral | feito |
| Renumeração após reordenar | `ProjectStore::renumberCuesSequential` | Ctrl+R | feito (altera Q_number MSC) |
| UI pt-PT via `cuedeck::u8s` | UI | revisão contínua | parcial |
| Sem certificação de hardware inventada | política de produto | PROGRESS + pacotes | feito (política) |
| OSC de controlo | UI aviso + `praticas-osc.md` | sem servidor | pendente (stub honesto; não implementado) |
| Fade Stop All configurável | `Project.stopAllFadeSec` | `project_roundtrip` + Definições | feito |
| Cue Fade de bus | `AudioEngine::fadeBusGainDb` + dispatcher | demo cue 10; `fade_stop_math` (stop) | parcial (rampa linear por bloco; sem curva dB) |
| Reabertura após falha parada | `SessionLock` | aviso status; sem autoplay | feito |
| Stream Deck / Companion | `praticas-stream-deck.md` | expansão | pendente (atalhos/MIDI entretanto) |
| MIDI Send cue | `MidiSendParser` + `CommandDispatcher` | `midi_send_cue` | feito (note/noteoff/cc/pc/pb/cp/kp; sem SysEx arbitrário) |
| Timecode cue | `CommandDispatcher` + `TimecodeClock` | `timecode_cue` | feito (posiciona TC interno; sem LTC OUT) |
| Recall de snapshots | `ProjectStore.snapshots` + `onSnapshotRecall` | `project_roundtrip`, `snapshot_recall` | parcial (só gains de bus; sem plugins) |
| Captura de snapshot | `ProjectStore::captureBusGainsSnapshot` + Definições | `snapshot_recall` | parcial (só gains; bloqueado em Espetáculo) |
| Remover snapshot | `removeLastSnapshot` + Definições | UI; limpa mediaPath de cues Snapshot | feito |
| Preflight números/grupos/paths | `PreflightService` | `cue.duplicate-number`, `group.empty`, `group.orphan-child`, `midisend.invalid`, `timecode.invalid`, `media.empty-path`, `wait.zero-duration`, `fade.missing-bus`, `secondary.clocks-independent` | feito |
| Entrada em Espetáculo | `MainComponent` onModeChanged | resumo preflight na status bar; autosave off | feito |
| Guardar como / Reabrir ficheiro | `MainComponent` FileChooser + `saveProjectToFile` | UI; bloqueado em Espetáculo | feito |
| Restaurar backup rotativo | `restoreProjectFromBackup` + Definições | `.bak1`–`.bak3`; sem autoplay; bloqueado em Espetáculo | feito |
| Projecto vazio / demo / nome | `makeBlankProject` + Definições | UI Geral | feito |
| Cue MidiSend NoteOff path | `MidiSendParser` | `midi_send_cue` | feito |

## Próxima fatia exacta

1. Perfil medido no PC de referência antes de subir `CUEDECK_MAX_VOICES`.
2. Isolamento VST fora de processo quando o host OOP existir de verdade.
3. Multi-cue-list MSC; LTC/MTC físico + bus TC; Stems cursor; MMC shuttle.

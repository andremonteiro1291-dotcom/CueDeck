# Plano de correção — lista `docs/bugs.md` (12 itens)

**Estado:** **P0 em validação** (1 + 12). **#13** feito. **P1 #6:** Analisar = **libebur128** (EBU R128) → Trim implícito (± dB para −23 LUFS) + ganho/saídas livres; Desfazer normalização. Exemplo de validação: música com ~−4,3 LUFS → Trim ≈ **−18,7 dB**. Ver `docs/loudness-r128-research.md`.  
**Data:** 2026-12-15  
**Fontes consultadas:** Context7 (JUCE), Exa (QLab 5 docs, SCS drag-and-drop, SOS/EBU test tones, fórum JUCE DocumentWindow / multi-monitor), código CueDeck actual (`CuesView`, `CueInspector`, `PadBank`, `KeyBindingStore`, `MidiCommandRouter`, `TestToneGenerator`).

---

## Ordem de prioridade sugerida (fases)

| Fase | Itens | Motivo |
|------|-------|--------|
| **P0 — fluxo diário partido** | **1**, **12** | Criar cues a partir da biblioteca é operação base; tooltips são baratos e reduzem erros no mesmo sítio. |
| **P1 — inspetor / lista** | **6**, **7** | UX da cue e cor na linha afectam ensaio contínuo; playhead + analisar áudio são bugs funcionais. |
| **P2 — biblioteca e pads** | **4**, **2** | Menu da biblioteca alimenta pads e cues; pad modes já existem no modelo (`PadMode`). |
| **P3 — mixer** | **5** | Renomear / gear / desactivar saídas — consolidação de routing. |
| **P4 — shell Definições** | **8**, **11** | Mesma janela: abas em linha + limpeza visual + aviso sync. |
| **P5 — operação multi-ecrã** | **3** | Janela destacável + touch — maior esforço UI/lifecycle. |
| **P6 — áudio de ensaio e MIDI** | **10**, **9** | Extensões de tom de teste; MIDI learn completo sobre `ActionCatalog`. |

Corrigir **um a um** dentro de cada fase; validar com o utilizador antes de avançar de fase.

---

## Perguntas ao utilizador (resolver antes / durante P0–P1)

Respostas concretas evitam refazer trabalho.

1. **Drag biblioteca → lista (#1):** Em QLab/SCS, soltar **em cima** de uma cue **substitui o alvo**; soltar **entre linhas / zona vazia** **cria** cue(s). Queres:  
   - **A)** sempre criar cue nova (nunca atribuir por drag);  
   - **B)** criar na zona vazia / entre linhas, e atribuir só se soltar sobre a linha (com highlight claro);  
   - **C)** modificador (ex. Alt = atribuir, sem Alt = criar)?  
   - **Decisão (2026-12-15):** **B**.
2. **Título do painel da cue (#6):** Preferência de nome? Exemplos: «Detalhe da cue», «Propriedades», «Cue», «Edição».  
   - **Decisão (2026-12-15):** «Detalhes da cue» (não «Propriedades»).
3. **Cor da cue (#7):** Paleta fixa (estilo QLab, ~8–20 cores) ou color picker livre? A cor aplica-se só à **linha da lista**, ou também ao cabeçalho do painel / pads ligados?  
   - **Nota:** «Cabeçalho» = o topo/área de título da cue na lista ou na vista principal (não a barra da janela da app).  
   - **Decisão (2026-12-15):** paleta fixa (~8–20 cores); cor **só na linha da lista** — não no cabeçalho nem nos pads.
4. **Pads (#2):** Os modos `Restart` / `Overlap` / `Toggle` / `WhileHeld` já existem. «Colocar e repetir» / «só uma vez» é **o mesmo** que estes modos, ou queres um controlo **à parte** (one-shot vs loop do ficheiro)?  
   - **Decisão (2026-12-15):** controlo **à parte** numa **meia aba** própria (half-tab), no mesmo padrão já usado nas cues — abre e fecha; volumes e configurações normais; textos em português e nas outras línguas suportadas (i18n).
5. **Mensagem soundcheck (#10):** Voz **sintetizada** (TTS Windows), ficheiros **WAV embutidos**, ou tom + beep L/R sem fala (estilo EBU/GLITS)?  
   - **Decisão (2026-12-15):** voz sintetizada (TTS) **com beeps a seguir**; sequência exemplo: «sound check, cue deck, left» → ruído rosa (L) → «right» → ruído rosa (R).
6. **Desactivar saída (#5):** «Desactivar» = **mute** do bus, **omitir do device map**, ou **esconder** a coluna do mixer?  
   - **Decisão (2026-12-15):** desactivação **total** do áudio (não sai som em lado nenhum); a saída **permanece visível** nos menus mas **não seleccionável**; a selecção anterior mantém-se; aspeto semi-transparente / semi-cinzento (ou similar) para indicar inactiva. (Corrigido: **não** desaparece dos menus.) Se o utilizador tentar activar/usar essa saída numa cue, mostrar mensagem a dizer que a saída/cue está desactivada e a pedir para a activar nas configurações.
7. **Janela de pads (#3):** Ao fechar a janela destacada, os pads **voltam** ao painel principal automaticamente?  
   - **Decisão (2026-12-15):** **Sim** — ao fechar a janela exterior, os pads voltam ao painel principal. Além disso, os pads devem poder estar **ao mesmo tempo** na janela principal **e** na janela exterior (espelho); não é obrigatório fechar a exterior para os ver no principal. Controlos/opções **iguais e síncronos** em tempo real: qualquer alteração numa janela reflecte-se na outra.
8. **MIDI (#9):** Escopo v1 = mapear as **mesmas** acções do `ActionCatalog` (GO, Stop, pads…), ou também **CC contínuos** (faders)?  
   - **Decisão (2026-12-15):** **todos** os controlos possíveis e imagináveis na v1 (não só `ActionCatalog`). Pedido: pesquisar o que outros softwares usam; pesquisar GitHub/JUCE; tentar que tudo funcione correctamente. Ver secção **«Pesquisa MIDI (v1)»** abaixo.

---

## Item 1 — Drag biblioteca → lista de cues

**O quê:** Arrastar media da biblioteca para a lista deve **criar cue nova** (comportamento pedido); hoje `handleLibraryMediaDrop` resolve a linha sob o rato / selecção e chama `onAssignLibraryPath` (atribui à cue existente). O inspetor também aceita drop (`CueInspector::itemDropped`).

**Abordagem técnica:**
- Seguir padrão **SCS/QLab**: indicador visual de inserção (já há `dragInsertRow` para reorder) vs highlight de «atribuir a esta cue».
- Separar gestos: `createAudioCueWithPath(path, insertIndex)` vs `assignPathToCue(cueId, path)`.
- Garantir que drop no **waveform do inspetor** não compete de forma ambígua com a lista (ou documentar: inspetor = só atribuir).
- JUCE: manter `DragAndDropContainer` / `DragAndDropTarget` (já em uso); melhorar `itemDragMove` para feedback.

**Dúvidas:** resolvida — decisão **B** (criar entre linhas/vazio; atribuir sobre a linha com highlight).

---

## Item 2 — Pads ↔ biblioteca + configurações

**O quê:** Atribuir sons aos pads a partir da biblioteca; modos colocar/repetir vs uma vez; UX clara de atribuição.

**Abordagem técnica:**
- Reutilizar `PadMode` (`Restart`, `Overlap`, `Toggle`, `WhileHeld`) em `PadBank.h` — alinhar labels pt-PT aos pedidos («repetir» / «só uma vez») se forem o mesmo conceito.
- UI: painel/biblioteca embutida nos pads **ou** drop da biblioteca global + menu «Atribuir ao pad N» (espelha QLab carts / secondary window).
- Persistência já via `ProjectStore` (`mode` JSON).

**Dúvidas:** pergunta 4; também: biblioteca **só** no painel pads ou partilhar o painel global?

---

## Item 3 — Pads em janela separada + touch

**O quê:** Botão para destacar pads para outro monitor; funcionar em ecrãs normais e touch.

**Abordagem técnica:**
- JUCE: `DocumentWindow` / content `addToDesktop` + `Desktop::getInstance().getDisplays()` para posicionar no monitor secundário (fórum JUCE).
- Referência produto: QLab **Open in New Window** / secondary windows (sem toolbar completa).
- Touch: alvos ≥ ~40–48 px, sem depender só de hover; `setUsingWindowsMultiTouch` se necessário; gestos simples (tap = trigger).
- Estado: guardar bounds da janela em AppData; re-dock no fecho.

**Dúvidas:** pergunta 7; a janela deve ser **always-on-top** em modo Espetáculo?

---

## Item 4 — Menu da biblioteca

**O quê:** Importar (já existe), renomear, apagar, duplicar (+ sugestões).

**Abordagem técnica:**
- `PopupMenu` / botões na `CueLibraryPanel`; operações no store/ficheiros do projecto (`media/`).
- Apagar: confirmar se remove só referência ou ficheiro em disco; actualizar cues que apontam para o path.
- Duplicar: cópia de ficheiro + nova entrada.
- Sugestões fase 2: revelar no Explorador (`File::revealToUser`), propriedades (duração via `AudioFormatReader`), criar cue / atribuir.

**Dúvidas:** apagar ficheiro em disco vs só da lista? Renomear actualiza paths das cues automaticamente?

---

## Item 5 — Mixer: nome, roda dentada, desactivar

**O quê:** Renomear saídas; gear abre definições da saída juntas; desactivar saídas individualmente.

**Abordagem técnica:**
- Modelo: `OutputBus` / slots em `ProjectStore` + `AudioEngine` (`slots[].enabled` já existe no motor).
- UI: botão gear por coluna → `CallOutBox` ou `DialogWindow` com nome, device, canais, enabled — **sem** saltar para Definições→Áudio.
- Desactivar: alinhar UI do mixer com `enabled` do engine (silêncio + UI dimmed).

**Dúvidas:** pergunta 6.

---

## Item 6 — Menu/inspetor da cue (pacote grande)

**O quê:** Clareza do menu; tooltips em «Volta ao contínuo» / auto-save; Repetir mais legível; cue inactiva com cor distinta; espectro editável com preview audível; «Analisar áudio» a **aplicar** normalização; novo título; formatação; **playhead** na onda; tempos/barra maiores.

**Abordagem técnica:**
- Renomear label UI (string pt-PT); `SettableTooltipClient` + `TooltipWindow` (JUCE: `setTooltip` + janela tooltip na app).
- Cue `enabled == false`: estilo na `CuesView` list (opacidade / badge) — distinto da cor de nota (#7).
- Waveform: playhead = posição de transporte da voz da cue (`AudioEngine` / Now Playing) mapeada a pixels; scrub opcional com preview (requer read short / transport preview bus).
- «Analisar áudio»: ligar estimativa LUFS/TP a acção **Aplicar ganho** (undo via `ProjectUndoStack`); sem isto o botão é só informativo — bug real.
- Espectro/onda «não faz nada»: auditar `AudioEditWindow` / inspetor — gestos de trim devem alterar `in/out` e haver audition.

**Dúvidas:** pergunta 2; scrub na onda durante Espetáculo permitido?

---

## Item 7 — Cor em toda a cue

**O quê:** Cor de linha completa, separada das cores das notas.

**Abordagem técnica:**
- Campo dedicado no modelo (ex. `cue.listColor`) ≠ cor de nota; paint na row (QLab: barra à esquerda / fill da row).
- Persistência schema: se necessário incrementar `schemaVersion` com migração.

**Dúvidas:** pergunta 3.

---

## Item 8 — Definições responsivas com abas

**O quê:** Janela redimensionável; Geral / Áudio / Remoto / Atalhos numa linha; conteúdo em baixo.

**Abordagem técnica:**
- `TabbedComponent` ou `TabbedButtonBar` + viewport scroll no conteúdo (padrão JUCE).
- `DocumentWindow`/`DialogWindow` com `setResizable(true)`; guardar tamanho.
- Coordenar com item **11** (mesma shell).

**Dúvidas:** abas adicionais (MIDI, Estilos) na mesma barra?

---

## Item 9 — Atalhos MIDI

**O quê:** Lista de atalhos inclui MIDI; receber e executar **todo** o espectro de controlos (decisão pergunta 8).

**Abordagem técnica:**
- Base actual: `MidiCommandRouter` (Note On/CC → `Command`, learn, persistência). Expandir para modelo tipo Ableton/OpenDJ: **destino** = acção discreta **ou** parâmetro contínuo.
- Unificar UI em Definições→Atalhos: teclado + MIDI (learn) + lista editável de mapeamentos.
- JUCE: `MidiInput::openDevice` + callback — **nunca** UI no thread MIDI; `MessageManager::callAsync` → dispatcher / setters atómicos.
- Persistência: ficheiro/JSON de mapeamentos (como OpenDJ `mappings/*.json`) + perfil por máquina.
- Feedback opcional fase 2: MIDI Out para LEDs/faders motorizados (SCS/Ableton Remote Out).

**Dúvidas resolvidas:** escopo = tudo na v1. Restante: priorizar ordem de implementação se o calendário apertar.

---

## Pesquisa MIDI (v1) — boas práticas e controlos a suportar

**Fontes (2026-12-15):** QLab 5 docs (Workspace MIDI / MSC); Show Cue Systems (Cue Control + Control Surface); Ableton Live 12 MIDI Map; GitHub/exemplos JUCE: OpenDJ (JSON mappings + learn), Element (MIDI mapping panel), Amp Forge / Tracktion patterns, MidiLearnTest, gearmulator `midiLearnMapping`.

### O que os outros fazem

| Software | Entrada MIDI | Contínuos | Learn | Notas |
|----------|--------------|-----------|-------|-------|
| **QLab** | Note On/Off, Program Change, Control Change; **MSC** (GO, STOP=pause, RESUME, LOAD, ALL_OFF/Panic, STANDBY±, RESET…) | CC com valor; fades em cues de envio | Capture por controlo | Canal 1–16 ou Any; cuidado Note On vel=0 = Note Off |
| **SCS** | Note On, PC, MSC, MMC, MTC, ETC presets, Custom | Master/device faders via CC; BCR/BCF/nanoKONTROL | Test MIDI Input | Cue numbers 1–127 (excepto ETC); surfaces 2-way |
| **Ableton** | Notes + absolute/relative CC + pitch bend + 14-bit | Faders/knobs com Min/Max; takeover modes | MIDI Map Mode (clicar destino + mexer hardware) | Remote In/Out; relative encoders |
| **OpenDJ (JUCE)** | JSON mappings; Note/CC/pitch; absolute/relative/14-bit | Deck/mixer params | Learn + Shift layer | Modelo bom para CueDeck |
| **Element / Amp Forge** | Notes, CC, programs → acções e params | Expression CC → parâmetros | Learn + painel de mappings | Persistência de mapas |

### Boas práticas a adoptar no CueDeck

1. **Dois tipos de destino:** (a) **momentâneo** — Note On / CC edge / PC → GO, Stop, Panic, pad N, next cue…; (b) **contínuo** — CC 0–127 (e 14-bit se útil) → ganho master/bus, pan, cue gain.
2. **MIDI Learn** estilo Ableton: activar learn no destino → próximo evento MIDI válido grava o binding.
3. **Filtro de canal** (1–16 ou Any); ignorar Note On com velocity 0 como “soltar” (já parcialmente no router).
4. **Sem trabalho pesado no callback MIDI** — só enfileirar; aplicar no message/audio thread com atomics onde for ganho.
5. **Persistência** clara (JSON/AppData) + import/export; bindings por máquina (como teclado).
6. **MSC** (subset QLab/SCS) como camada show-control opcional na v1 se o calendário permitir — senão v1.1, mas manter na lista de requisitos.
7. **Takeover** para faders não motorizados (pick-up / value matching) — evita saltos (Ableton/SCS).
8. **Conflitos:** teclado + MIDI na mesma acção = ambos activos; um binding MIDI por destino (substituir no learn) com Undo.

### Lista de controlos a mapear (v1 — ambiciosa)

**A — Transporte / show (momentâneos)**  
GO · Preparar GO / standby ± · Pause / Resume · Stop All · Panic · Correct Last GO · Play/Pause cue seleccionada · Enable/Disable cue · Loop on/off

**B — Navegação lista**  
Seleccionar cue anterior/seguinte · Saltar para número (via PC ou nota+valor) · Ensaiar a partir daqui

**C — Pads**  
Trigger pad 1…N · Stop pad · Modo pad (se aplicável) · Página de pads

**D — Mixer / níveis (contínuos + mute)**  
Master gain · Por cada saída/bus: gain, mute, solo · Limiter ceiling (opcional) · Ganho da cue seleccionada / voz activa

**E — Biblioteca / edição (se seguro em ensaio)**  
Importar · Atribuir media · (bloquear em Espetáculo o que já for bloqueado no teclado)

**F — Remoto / sistema**  
Ligar/desligar servidor remoto · Verificar updates (baixo prioridade)

**G — Mensagens MIDI a aceitar**  
- Note On / Note Off (com regras de velocity)  
- Control Change (7-bit; 14-bit MSB/LSB onde fizer sentido)  
- Program Change  
- Pitch Bend (opcional para um destino contínuo)  
- **MSC** subset: GO, STOP, RESUME, LOAD, ALL_OFF, STANDBY±, RESET (alinhado a QLab)  
- Relative CC / encoders (inc/dec) para knobs

**H — Fora de v1 se tempo falhar (registar, não esquecer)**  
SysEx genérico arbitrário · MMC completo · MTC (já suspenso no produto) · motorized feedback completo

### Estado no código CueDeck hoje

- `MidiCommandRouter`: Note On + CC → `Command` / arm standby; `beginLearn`; defaults; sem UI rica de CC contínuos nem MSC.
- `KeyBindingStore` / `ActionCatalog`: teclado por `actionId` — base para unificar destinos discretos.
- Próximo passo de implementação: alargar destinos contínuos + painel Learn na UI de atalhos, depois MSC.

---

## Item 10 — Tom de teste (white / rosa / soundcheck L→R)

**O quê:** White noise, pink noise, mensagem «soundcheck, cueDeck» e L+R **na mesma passagem** sequencial.

**Abordagem técnica:**
- `TestToneKind`: já há `Sine` / `Pink`; acrescentar `White` (RNG branco no callback, como pink).
- Mensagem: preferir assets WAV curtos embutidos **ou** sequência beep L depois beep R se TTS for frágil; referência broadcast: EBU R49 / GLITS (SOS) — L/R inequívocos.
- Sequencer de ensaio: um «preset» que encadeia voice stereo → L → R sem parar.

**Dúvidas:** pergunta 5; nível alvo (ex. −18 dBFS)?

---

## Item 11 — Estilos / organização / sync

**O quê:** Separação visual clara; sync/timecode seleccionável mas com aviso de «próxima versão».

**Abordagem técnica:**
- Agrupar secções com headers/`GroupComponent`; desactivar controlos LTC/MTC com banner pt-PT (já há política LTC suspenso no PROGRESS).
- Não reactivar timecode nesta fase — só UX honesta.

**Dúvidas:** texto exacto do aviso? Remover opções vs deixá-las disabled?

---

## Item 12 — Tooltips «Nova cue»

**O quê:** Hover em cada tipo de nova cue mostra explicação.

**Abordagem técnica:**
- `setTooltip` em cada item do menu/toolbar; garantir `TooltipWindow` no top-level (MainComponent).
- Textos curtos pt-PT por tipo (Áudio, Espera, Grupo, …).

**Dúvidas:** tooltips também em touch (long-press)?

---

## Critérios de saída por item

- Comportamento validado manualmente pelo utilizador.
- Teste unitário quando houver lógica pura (MIDI map, test-tone sequencing, schema cor).
- Actualizar `docs/bugs.md` (mover para **Corrigidos**) + `docs/PROGRESS.md` no fim de cada fase.
- Sem release GitHub até fecho de fase acordada (ou pedido explícito de 0.9.4).

---

## Referências rápidas

- QLab 5 — criar cues / drag ficheiros / secondary windows / cue color: https://qlab.app/docs/v5/
- SCS — drag para lista cria após highlight: Show Cue Systems help «Drag and Drop»
- JUCE — `DragAndDropTarget`, `FileDragAndDropTarget`, `DocumentWindow`, `MidiInputCallback`, `SettableTooltipClient` (Context7 `/juce-framework/juce`)
- SOS / EBU — pink noise, stereo ident L/R (R49, GLITS)

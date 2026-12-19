# Pesquisa — janela de espectro / marcadores IN–OUT (CueDeck)

**Data:** 2026-12-15  
**Âmbito:** pesquisa + implementação (2026-12-15) em `WaveformRegionWindow` + `CueInspector`.  
**Estado:** Fase A+B em curso no código — handles só, sem «Ouvir região», botão expandir, zoom scroll, enquadrar, OK.

Fontes: documentação oficial QLab 5, Ableton Live 12, guias Bitwig; padrões Reaper (atalhos); exemplos open source (SonoBus WaveformTransport, AudioClipEditor MIT, TestWaveEdit CC0, JustASample/SampleEditor). SCS: documentação pública detalhada de waveform IN/OUT é escassa — alinhar com QLab como referência de live show.

---

## 1. O que fazem os produtos de referência

### QLab 5 (live performance — referência principal)

| Aspecto | Comportamento |
|---------|----------------|
| **IN / OUT** | Triângulos cinzentos no topo da onda (start / end). Arrastar o handle **ou** editar campos de tempo. |
| **Selecção por arrasto** | Existe, mas **não** define sozinha o start/end: serve de atalho com ⇧I / ⇧O para «crop» rápido. |
| **Zoom** | Scroll vertical sobre a onda; trackpad pinch; botões +/−; ⌘+/⌘−. |
| **Expandir** | Inspector pode «pop out» da janela principal (botão na barra de tabs) — edição grande sem sair do modelo da cue. |
| **Preview** | Botão dedicado (V) — separado dos marcadores. |

Conclusão QLab: **handles de start/end são o controlo canónico**; o drag de selecção é secundário. Zoom com scroll é esperado. Vista compacta no inspector + opção de área maior.

### Ableton Live 12 (DAW)

| Aspecto | Comportamento |
|---------|----------------|
| **IN / OUT** | Marcadores de start/end no Sample Editor do Clip View; arrastar ou setas; «Set» na playhead. |
| **Loop** | Brace de loop **separado** dos start/end (não misturar com região de cue). |
| **Zoom** | Arrastar na régua de tempo; rueda; overview com rectângulo de vista. |
| **Fit** | **W** = fit conteúdo à largura; **Z** = zoom à selecção; **X** = voltar. |
| **Seek / scrub** | Área de scrub distinta da edição de marcadores. |

Conclusão Ableton: separar claramente **região de reprodução**, **seek/scrub** e **zoom/fit**. Fit-to-width é atalho de primeira classe.

### Bitwig

Foco em clips/eventos com bordas arrastáveis e Detail Editor; navegação por eventos relevantes. Padrão DAW: borda = trim, não «pintar» região com drag livre como único meio.

### Reaper

Zoom horizontal centrado no cursor / com modificadores; **Zoom to time selection** e **Zoom out to project**; trim por bordas de item. Fit / zoom-to-selection são gestos habituais.

### SCS (Show Cue Systems)

Documentação pública detalhada de waveform IN/OUT é limitada nesta pesquisa. Para live show, o alinhamento seguro é o modelo QLab (handles + tempos numéricos + preview separado).

---

## 2. Exemplos open source (padrões técnicos)

| Projecto | Licença | Padrão útil |
|----------|---------|-------------|
| **SonoBus** `WaveformTransportComponent` | GPL | Hit-test nas margens (`draggingLoopEdge`); swap se cruzar; **não copiar código** — só a técnica. |
| **AudioClipEditor** | MIT | Ajustar **uma** borda de cada vez (cursor ↔); selecção ≠ trim permanente. |
| **TestWaveEdit** | CC0 | Zoom centrado no rato; cutlist; bom para zoom, não obrigatório migrar UI. |
| **JustASample / SampleEditor** | (ver repo) | Handles SAMPLE_START/END com hit-test + dim fora da região. |
| **purrfect-cut** | AGPL | Wheel zoom no ponteiro; botões zoom in/out/**fit**/selection — padrão de toolbar. |

**Não** vendorar GPL/AGPL. Reimplementar a técnica (hit-test ~10–12 px, cores distintas, dim fora da região) com tokens CueDeck.

---

## 3. Boas práticas de UX (síntese)

1. **Um gesto = um job**  
   - Arrastar **IN** ou **OUT** = definir onde a cue corre.  
   - Clique no meio da onda **não** deve criar uma nova região (evita o «erro estranho» reportado).  
   - Seek / playhead = controlo **independente** (Ableton scrub ≠ clip markers).

2. **Feedback visual**  
   - Fora de IN–OUT: escurecido.  
   - Handles com cor distinta (ex. IN=`accent`, OUT=`warning`) + rótulos curtos.  
   - Cursor `LeftRightResize` só junto aos handles.

3. **Zoom**  
   - Roda do rato sobre a onda = zoom horizontal centrado no ponteiro (QLab / editores MIT).  
   - Botão **«Enquadrar» / zoom-to-fit** = `view = ficheiro inteiro` (equivalente Ableton **W** / Reaper zoom out to project).  
   - Opcional depois: zoom à região IN–OUT (Ableton **Z**).

4. **Vista compacta vs. janela grande**  
   - Compacta no inspetor: overview + handles + campos início/fim.  
   - **Mini botão expandir** (ícone maximizar) — não depender de duplo clique (fácil de confundir com outras acções).  
   - Janela maior: mesmos marcadores + seek + zoom scroll + enquadrar + **OK** (aplica `startSec`/`endSec`) / Cancelar (descarta).  
   - Ao OK: store + scheduler + onda do inspetor actualizam de imediato (como QLab inspector pop-out, mas com confirmação explícita se quisermos undo limpo).

5. **«Ouvir região»**  
   - Remover da UI de marcadores. Preview, se voltar, deve ser botão/gesto **aparte** (como V no QLab), nunca misturado com trim.

---

## 4. Recomendação para o CueDeck (manter visual actual)

### Fase A — onda no inspetor (vista principal)

1. Remover selecção por arrasto livre (`DragKind::create`).  
2. Remover completamente «Ouvir região» (botão + handlers).  
3. Só handles **IN** / **OUT** arrastáveis → gravam `CueDefinition::startSec` / `endSec` (0 no fim = até ao EOF, como hoje).  
4. Visual CueDeck: dim fora da região; IN=`tokens::accent`; OUT=`tokens::warning`; playhead existente mantém-se.  
5. Mini botão **expandir** no canto da waveform (não duplo clique).

### Fase B — janela maior do espectro

1. `DocumentWindow` (ou diálogo) com a **mesma** lógica de handles (idealmente componente partilhado, não duas implementações).  
2. **Seek bar** independente dos marcadores.  
3. **Zoom** com roda do rato (centro = ponteiro).  
4. Botão **«Enquadrar»** (zoom-to-fit: vista = duração total).  
5. Campos ou readouts IN/OUT; botões **OK** / **Cancelar**.  
6. OK → `updateCue` região + refresh imediato do inspetor. Cancelar → fecha sem gravar.  
7. Sem botão «Ouvir região» nesta janela (nesta fase).

### Fase C — opcional (depois de validar A+B)

- Atalhos ⇧I / ⇧O com playhead (estilo QLab).  
- Zoom à região IN–OUT.  
- Overview strip (minimap) estilo Ableton Clip Overview.

### O que **não** fazer

- Não copiar código GPL (SonoBus) / AGPL.  
- Não voltar a misturar trim com «seleccionar região a arrastar».  
- Não usar a janela `AudioEditWindow` (Remover/Silenciar/Manter) como substituto da região de **reprodução** da cue — são jobs diferentes (edição destrutiva de documento vs. `startSec`/`endSec` no GO).

---

## 5. Critérios de aceite (quando implementar)

- [ ] Arrastar no meio da onda **não** altera IN/OUT.  
- [ ] Arrastar handles altera tempos e o GO respeita a região.  
- [ ] «Ouvir região» inexistente na UI.  
- [ ] Botão expandir abre janela; OK sincroniza; Cancelar não.  
- [ ] Scroll = zoom; «Enquadrar» mostra o ficheiro completo.  
- [ ] Look & feel = `LookAndFeelTokens` CueDeck.

---

## 6. Próximo passo

Após aprovação deste relatório: retomar implementação na ordem **Fase A → Fase B**, com build Release e reabertura do `CueDeck.exe` para validação manual.

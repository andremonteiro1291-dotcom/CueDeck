# Pesquisa — editor de áudio open source para o CueDeck

**Data:** 2026-12-15  
**Pedido:** não desenvolver um editor do zero; ou (1) migrar ferramenta open source permissiva com visual CueDeck, ou (2) reescrever o editor actual inspirado numa ferramenta estudada.

## O que o CueDeck já tem

`AudioEditWindow` + `AudioEditModel` / `AudioEditCache`:

- Onda com selecção por arrasto, zoom, Remover / Silenciar / Manter / Ganho −6 dB, Undo, Aplicar, Exportar WAV.
- **Falta crítica:** pré-escuta fiável da selecção («Ouvir»); o caminho ia para `bus.preview`, que muitas vezes falha sem slot dedicado — parece que «não faz nada».
- Modelo de edição já é não destrutivo (documento de ops), alinhado com show control.

## Candidatos (licença e encaixe)

| Projecto | Licença | Stack | Oferece | Migrável para CueDeck? |
|----------|---------|-------|---------|------------------------|
| [yu2924/TestWaveEdit](https://github.com/yu2924/TestWaveEdit) | **CC0** | JUCE 7 | Cutlist não destrutivo, undo, zoom centrado no rato, playback | **Sim como referência / código a adaptar** (pequeno, permissivo) |
| [inhahe/AudioClipEditor](https://github.com/inhahe/AudioClipEditor) | **MIT** | Win32 + Media Foundation + WASAPI | Selecção, crop, *play selection* correcto | **Não migrar** — não é JUCE; só inspiração UX |
| [b451c/SneakPeak](https://github.com/b451c/SneakPeak) | **MIT** | C++ / WDL / extensão REAPER | Editor de waveform avançado + preview | **Não migrar** — acoplado ao REAPER |
| [samplaman/owmb](https://github.com/samplaman/owmb) | MIT (+ termos JUCE) | JUCE 8 app completa | Editor waveform/espectral, play selection | **Impraticável migrar** (app enorme); só padrões |
| [orange303-afk/sonicator](https://github.com/orange303-afk/sonicator) | **AGPL-3** | JUCE | Trim, preview, normalize | **Rejeitar** — AGPL incompatível com produto fechado |
| [SpeakingColors/purrfect-cut](https://github.com/SpeakingColors/purrfect-cut) | **AGPL-3** | JUCE | Cut/trim/fade/play | **Rejeitar** — AGPL |
| [glenwrhodes/OpenDaw](https://github.com/glenwrhodes/OpenDaw) | **GPL-3** | Qt + Tracktion | Clip editor completo | **Rejeitar** — GPL + motor pesado |
| [Tracktion/tracktion_engine](https://github.com/Tracktion/tracktion_engine) | GPL / comercial | JUCE module | Clips, trim, transport | **Demasiado pesado** + custo/licença para CueDeck |
| Tutorial JUCE [AudioThumbnail](https://juce.com/tutorials/tutorial_audio_thumbnail/) | JUCE (já no projecto) | JUCE | Desenho de onda + player demo | Já disponível; base oficial |

## Recomendação concreta

**Opção escolhida: (2) reescrever / completar o editor actual, inspirado em TestWaveEdit + UX de play-selection do AudioClipEditor — sem migrar uma app inteira.**

### Porquê não (1) migrar uma app

- Não existe um editor JUCE **pequeno, maduro e só MIT/BSD/CC0** que cubra selecção + remove/silence/keep + preview e se deixe «trocar a pele» para o CueDeck sem arrastar metade de um DAW/sampler.
- AGPL (Sonicator, Purrfect Cut) e GPL/Tracktion bloqueiam ou encarecem o CueDeck.
- AudioClipEditor (MIT) tem exactamente o fluxo «Ouvir selecção», mas é Win32 puro — migrar = reescrever em JUCE de qualquer forma.
- OWMB é JUCE+MIT na declaração, mas é um produto completo (browser 3D, sampler, FX); migrar = meses e risco de licença JUCE/AGPL no empacotamento.

### Porquê TestWaveEdit como âncora

- Licença **CC0** (domínio público efectivo) — permissiva sem ambiguidade.
- Já é **JUCE** e foca cutlist não destrutivo + undo + zoom — o mesmo tipo de problema que `AudioEditDocument`.
- Pequeno o suficiente para **copiar ideias / trechos** para dentro de `AudioEditWindow` / `AudioEditModel`, mantendo LookAndFeel CueDeck.

### Plano de migração / reescrita (sem editor do zero)

1. **P0 — Região IN/OUT (2026-12-15):** handles arrastáveis na onda (técnica SonoBus / sample editors MIT — hit-test ~10 px, swap de extremos, dim fora da região). Cores CueDeck: IN=`accent`, OUT=`warning`. Sem botão «Ouvir».
2. **P1 — Seek bar independente:** slider de posição + playhead verde na onda (não altera IN/OUT).
3. **P2 — Modelo:** alinhar ops Remover/Silenciar/Manter com cutlist estável (inspiração TestWaveEdit CC0); manter `AudioEditCache::renderToWav` no Aplicar.
4. **P3 — UX:** handles de margem da selecção (inspiração AudioClipEditor); visual 100% tokens CueDeck.
5. **Não fazer:** embutir Sonicator/OWMB/Tracktion; segundo motor de áudio paralelo ao `AudioEngine`.

## Comparação rápida com o bug actual do «Ouvir»

| | AudioEditWindow actual | Alvo pós-plano |
|--|------------------------|----------------|
| Selecção | Sim | Manter |
| Remover/Silenciar/Manter | Sim (documento) | Manter + cutlist mais claro |
| Ouvir | Falha silenciosa (PREVIEW) | Play selection via motor CueDeck + fallback PA |
| Visual | CueDeck | CueDeck (sem UI alheia) |

## Conclusão

**Melhor opção concreta:** não migrar repositório completo; **reescrever o fluxo de pré-escuta e reforçar o editor existente** com padrões de [TestWaveEdit](https://github.com/yu2924/TestWaveEdit) (CC0, JUCE) e UX de play-selection de [AudioClipEditor](https://github.com/inhahe/AudioClipEditor) (MIT, só referência). Isso cumpre «não desenvolver do zero» (já há modelo + UI) sem risco AGPL/GPL.

# Pesquisa — desenho nítido de waveforms com zoom

**Data:** 2026-12-15  
**Âmbito:** só pesquisa e recomendação para `WaveformRegionWindow` (pixelização ao zoom).  
**Nota:** a correção dos marcadores IN/OUT na vista principal do inspetor pode seguir em paralelo; **não** implementar ainda o re-render dinâmico do zoom até aprovação deste plano.

---

## 1. Problema actual no CueDeck

`WaveformRegionWindow` pré-calcula um envelope fixo (~2048 bins min/max para o ficheiro inteiro). Ao fazer zoom, cada pixel da vista cobre um intervalo temporal mais estreito, mas o desenho continua a **estirar** os mesmos 2048 bins → a onda parece um “degrau” / pixelizada. O factor de zoom da roda (0,8 / 1,25) também é modesto, o que agrava a sensação de zoom “fraquinho”.

---

## 2. Técnica canónica: min–max por coluna de pixel (envelope)

Praticamente todos os editores sérios fazem:

```
para cada coluna x na vista:
  intervalo de amostras [s0, s1) que essa coluna representa
  lo = mínimo das amostras nesse intervalo
  hi = máximo das amostras nesse intervalo
  desenhar segmento vertical (ou rectângulo 1 px) de lo→hi
```

- **Zoom out:** muitas amostras por pixel → envelope.  
- **Zoom in até ~1 amostra/pixel:** ainda min–max (ou valor único).  
- **Zoom in extremo (&lt; 1 amostra/pixel):** passar a **polyline** entre amostras (e opcionalmente marcadores de sample), com interpolação linear ou Hermite — não esticar um thumbnail grosseiro.

Fontes: Audacity (summary information), BBC peaks.js / audiowaveform, JUCE `AudioThumbnail` (`MinMaxValue` + `refillCache` por largura em pixels), artigo halt.software “Drawing a week of audio”.

---

## 3. Mipmaps / multi-resolução (Audacity, peaks.js, DAWs)

| Nível | Ideia |
|-------|--------|
| K0 | amostras originais (ou leitura directa do ficheiro) |
| K8 / K11 / … | cada entrada = min/max de 2^K amostras |
| Redução | cada nível superior = min/max de 2 entradas do nível abaixo (potência de 2) |

Ao desenhar, escolhe-se o nível cuja resolução é **ligeiramente mais fina** do que amostras/pixel da vista, e agrega-se até 1 coluna. BBC/Audacity usam tipicamente dois níveis de summary (ex. 256 e 65536). Ableton/Reaper geram caches de peaks (`.asd`, etc.).

**JUCE `AudioThumbnail`:** um nível de cache (`sourceSamplesPerThumbnailSample`, muitas vezes 512) + ao zoomar além disso **relê amostras do source** (`getLevels`) para preencher 1 min/max **por pixel**. Por isso não fica tão pixelizado como um PNG estático — é o padrão a imitar.

---

## 4. Vectorial vs raster

| Abordagem | Uso |
|-----------|-----|
| **Rectângulos 1×N por coluna** (`fillRect` / `RectangleList`) | Zoom out — nítido e barato (é o que o `AudioThumbnail` faz). |
| **Path / linhas entre amostras** | Zoom in extremo. |
| **Textura/bitmap redimensionada** | Evitar para a onda principal — é a causa típica de pixelização. |

Anti-aliasing: com colunas de 1 px, o AA do JUCE nas linhas ajuda no zoom in; no zoom out, rectângulos opacos por coluna são preferíveis a paths densos (muitas arestas = lento).

---

## 5. Exemplos / referências

| Fonte | Licença / notas | Lição |
|-------|-----------------|--------|
| JUCE `AudioThumbnail` | AGPL/comercial (já no CueDeck) | Cache + refill **por pixel** da vista actual |
| Audacity summary / BBC audiowaveform + peaks.js | OSS | Min/max multi-escala; zoom out = summary, zoom in = samples |
| halt.software (mipmap K≈13) | Artigo técnico | Um nível de cache bem escolhido basta para vistas longas |
| StackOverflow mipmaps potências de 2 | Padrão | Construir níveis por half-size; escolher LOD por `log2(spp)` |
| Fórum JUCE “zoomable waveform” | Discussão | Não descartar amostras à toa; mipmaps ou read-per-pixel |

---

## 6. Recomendação para o CueDeck

### Objectivo

Na janela expandida, a nitidez deve acompanhar o zoom: **nunca** “esticar” um envelope de resolução fixa mais grosseira do que 1 bin ≈ 1 pixel.

### Plano concreto (quando for pedido implementar)

1. **Manter** um overview grosseiro (ex. 2k–8k bins) só para o primeiro paint / ficheiros enormes.  
2. **No `paint` (ou job em background cancelável):**  
   - `samplesPerPixel = (viewEnd - viewStart) * sampleRate / width`  
   - Se `samplesPerPixel ≥ 1`: para cada coluna, calcular min/max no intervalo (a partir do ficheiro via `AudioFormatReader`, ou de um mipmap se já existir).  
   - Se `samplesPerPixel < 1`: ler amostras e desenhar path (linhas) entre pontos.  
3. **Cache por vista:** guardar `(viewStart, viewEnd, width, generation)` e o buffer de colunas min/max; invalidar ao zoom/pan.  
4. **Opcional P1:** mipmap potências de 2 (K=8..14) construído uma vez ao abrir o ficheiro — acelera zoom out sem sacrificar zoom in.  
5. **Zoom da roda:** factor mais agressivo (ex. 0,65 / 1,55) e mínimo de span ~50 ms; **Enquadrar** = `view = [0, duration]`.  
6. **Não** usar `AudioThumbnail` como única solução se quisermos controlo fino dos handles; podemos reutilizar a *ideia* do refill-per-pixel ou, se for mais simples, um `AudioThumbnail` partilhado só para o desenho da onda (handles continuam custom).

### Critérios de aceite

- Zoom in forte: contorno da onda nítido, sem “escada” de 2048 degraus.  
- Zoom out: envelope estável, sem aliasing óbvio.  
- Enquadrar continua a mostrar o ficheiro completo.  
- Scroll continua responsivo em WAV típicos de show (&lt; ~10 min); MP3 pode usar thread + cache.

### O que não fazer

- Não redimensionar um bitmap da onda.  
- Não aumentar só `kBins` para 64k e manter o mesmo algoritmo de stretch — melhora pouco e gasta memória.  
- Não bloquear a message thread a varrer o ficheiro inteiro a cada frame de zoom.

---

## 7. Relação com o trabalho em paralelo

| Tarefa | Estado |
|--------|--------|
| Marcadores IN/OUT arrastáveis na vista principal | Correção de refresh a meio do drag (em paralelo) |
| Pixelização / zoom na janela expandida | **Aguarda** aprovação deste relatório antes de implementar |

---

## 8. Implementação (2026-12-15)

Refill min/max **por pixel** da vista actual (thread em background) + polyline no zoom extremo; factor de zoom 0,62 / 1,6. Tempos na UI: **M:SS** (&lt; 1 h) ou **H:MM:SS** (≥ 1 h).

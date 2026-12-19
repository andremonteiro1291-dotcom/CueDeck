# Pesquisa — analisador EBU R128 para substituir `LoudnessEstimate.cpp`

**Data:** 2026-12-15  
**Pedido:** não desenvolver do zero; migrar/adaptar implementação validada, licença permissiva.

## Estado actual do CueDeck

`LoudnessEstimate.cpp` **não** implementa EBU R128 / ITU-R BS.1770:

| Aspecto | Actual | R128 / BS.1770 |
|---------|--------|----------------|
| Filtro K-weighting | Não | Obrigatório |
| Momentary (400 ms) | Não | Sim (M) |
| Short-term (3 s) | Não | Sim (S) |
| Integrated + gating | Não — RMS global | Sim (I) + absolute/relative gate |
| True peak | Pico amostral (sem oversampling) | 4× (ou mais) oversampling + peak inter-sample |
| Fórmula | `20·log10(RMS) − 0.691` | −0.691 + 10·log10(mean of gated mean-squares) após K-filter |

Por isso um offset «−6 dB» após «normalizar para −23» é **só** `−23 − LUFS_aproximado` sobre um número não conforme — pode não coincidir com meters reais (Youlean, Domemaster, FFmpeg ebur128).

## Candidatos

| Projecto | Licença | O que calcula | Encaixe CueDeck |
|----------|---------|---------------|-----------------|
| **[jiixyj/libebur128](https://github.com/jiixyj/libebur128)** | **MIT** | M, S, I, LRA (TECH 3342), **true peak** | **Recomendado** — C ANSI, CMake, API pequena, usada por FFmpeg loudnorm / scanners |
| FFmpeg `ebur128` / `loudnorm` | LGPL/GPL (depende do build) | Scanner + normalização | Pesado; licença e dependência FFmpeg demasiado grandes |
| Código interno FFmpeg (port libebur128) | LGPL | Igual | Preferir libebur128 upstream MIT |
| JUCE meters / stubs vários | Várias | Quase nunca R128 completo | Não há módulo JUCE oficial R128 |
| libebur128 + loudness-scanner | MIT (lib) | CLI completa | Só a lib; o scanner GTK não interessa |

## Recomendação concreta

**Migrar [libebur128](https://github.com/jiixyj/libebur128) (MIT)** para `third_party/libebur128` (ou FetchContent) e reescrever só a fachada `LoudnessEstimate.cpp` / `.h` para chamar:

1. `ebur128_init` / `ebur128_add_frames_float` na região start–end  
2. `EBUR128_MODE_I | EBUR128_MODE_S | EBUR128_MODE_TRUE_PEAK`  
3. `ebur128_loudness_global` → integrated LUFS  
4. `ebur128_loudness_shortterm` (opcional na UI)  
5. `ebur128_true_peak` por canal → max dBTP  

Manter o visual CueDeck (diálogo Analisar, badge **Trim**, ganho a 0).  
Offset de normalização continua: `normalizeOffsetDb = targetLufs − integratedLufs` (−23 por omissão).

### Integração (2026-12-15) — feita

1. FetchContent `libebur128` **v1.2.6** (estático) no `CMakeLists.txt`; link `ebur128`.  
2. `docs/licenses.md` + `THIRD_PARTY_UI_LICENSES.md` actualizados (MIT + URL).  
3. `LoudnessEstimate.cpp` usa `ebur128_init` / `add_frames_float` / `loudness_global` / `loudness_shortterm` / `true_peak`.  
4. UI: diálogo «EBU R128 (libebur128)»; badge **Trim**; ganho e saídas livres.  
5. Validação manual: ficheiro de exemplo com Trim esperado ≈ **−18,7 dB** (integrated ≈ −4,3 LUFS → −23).  
6. Pendente opcional: teste unitário com WAV de referência ITU/EBU.

### O que NÃO fazer

- Portar FFmpeg completo  
- Reimplementar K-filter/gating à mão «do zero»  
- Confiar no RMS actual para decisões de normalização de show

## Conclusão

**Melhor opção:** **libebur128 (MIT)** — referência de facto, permissiva, I/S/M + true peak.  
O stub actual explica a desconfiança do utilizador nos valores; a correção correcta é **substituir a implementação**, não ajustar o −0.691.

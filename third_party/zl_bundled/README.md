# ZL Audio — VST3 empacotados (AGPLv3)

Binários oficiais Windows x86-64 (**não modificados**), extraídos das releases GitHub:

| Bundle | Release | Fonte |
|--------|---------|--------|
| `ZL Equalizer 2.vst3` | 1.4.2 | https://github.com/ZL-Audio/ZLEqualizer |
| `ZL Compressor.vst3` | 0.6.1 | https://github.com/ZL-Audio/ZLCompressor |
| `ZL Limiter.vst3` | 0.1.0 | https://github.com/ZL-Audio/ZLLimiter |

O CMake copia estes bundles para `$<TARGET_FILE_DIR:CueDeck>/plugins/` no POST_BUILD.  
O pacote portátil e o MSI incluem a mesma pasta `plugins/`.

**Oferta AGPL:** código-fonte nas tags/releases dos repositórios ZL-Audio acima.  
Os logos ZL não estão cobertos pela licença do código.

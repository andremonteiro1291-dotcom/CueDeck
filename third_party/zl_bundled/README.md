# ZL Audio — VST3 empacotados (AGPLv3)

Binários oficiais Windows x86-64 (não modificados), extraídos das releases GitHub:

| Bundle | Release | Repositório fonte |
|--------|---------|-------------------|
| `ZL Equalizer 2.vst3` | 1.4.2 | https://github.com/ZL-Audio/ZLEqualizer |
| `ZL Compressor.vst3` | 0.6.1 | https://github.com/ZL-Audio/ZLCompressor |
| `ZL Limiter.vst3` | 0.1.0 | https://github.com/ZL-Audio/ZLLimiter |

O CMake copia estes bundles para `$<TARGET_FILE_DIR:CueDeck>/plugins/` no POST_BUILD.
As árvores de fonte em `../ZLEqualizer`, `../ZLCompressor` e `../ZLLimiter` satisfazem a oferta AGPL.

**Nota de build:** os projectos ZL exigem Clang + fork JUCE própria + Highway; o CueDeck (MSVC)
não liga o código ZL ao EXE — carrega estes VST3 via o host VST3 já existente.

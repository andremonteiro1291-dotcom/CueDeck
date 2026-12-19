# third_party — dependências vendorizadas

Layout do CueDeck **v0.9.4**. Não mover pastas sem actualizar `CMakeLists.txt` e os scripts de packaging.

```
third_party/
├── zl_bundled/          # VST3 oficiais ZL (EQ / Compressor / Limiter) — AGPLv3
├── Frequalizer/         # EQ built-in (fonte) — BSD-3-Clause
├── ff_meters/           # Medidores — BSD-3-Clause
├── qrcodegen/           # QR codes — MIT (Nayuki)
├── THIRD_PARTY_UI_LICENSES.md
└── README.md            # este ficheiro
```

## Caminhos consumidos pelo build

| Artefacto | Caminho canónico |
|-----------|------------------|
| Fontes Frequalizer | `Frequalizer/Source/*` (+ `Resources/` para BinaryData) |
| Módulo ff_meters | `ff_meters/` (`juce_add_module`) |
| qrcodegen | `qrcodegen/qrcodegen.cpp` |
| Bundles ZL | `zl_bundled/ZL Equalizer 2.vst3`, `ZL Compressor.vst3`, `ZL Limiter.vst3` |

O CMake copia `zl_bundled/*` para `$<TARGET_FILE_DIR:CueDeck>/plugins/` no POST_BUILD.  
`scripts/Package-CueDeckPortable.ps1` e `packaging/CueDeck.wxs` esperam a mesma árvore em `plugins/` no pacote.

## Dependências via FetchContent (não nesta pasta)

| Artefacto | Origem CMake |
|-----------|--------------|
| **libebur128** v1.2.6 (MIT) | `CMakeLists.txt` → GitHub `jiixyj/libebur128` — análise EBU R128 |

## O que não deve estar aqui

- Clones completos ZLEqualizer / ZLCompressor / ZLLimiter (fonte em GitHub ZL-Audio)
- Extracções MSI (`zl_binaries/`)
- Airwindows, Monakai, sound_meter, 3D_knob_lnf (não shippados)

Licenças: [THIRD_PARTY_UI_LICENSES.md](THIRD_PARTY_UI_LICENSES.md) · [docs/licenses.md](../docs/licenses.md)

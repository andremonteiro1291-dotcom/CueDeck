# Licenças de UI / FX / utilitários de terceiros (CueDeck)

Atualizado: 2026-12-19. Sem dependências novas na 0.9.4 (JUCE 9.0.5, libebur128 v1.2.6, ZL, Frequalizer, ff_meters, qrcodegen).

| Componente | Origem | Licença | No pacote CueDeck |
|------------|--------|---------|-------------------|
| Frequalizer (DSP + editor) | https://github.com/ffAudio/Frequalizer | BSD-3-Clause | Sim — compilado no EXE |
| ff_meters | https://github.com/ffAudio/ff_meters | BSD-3-Clause | Sim — módulo ligado |
| ZL Equalizer 2 | https://github.com/ZL-Audio/ZLEqualizer | AGPLv3 (logos excluídos) | Sim — `zl_bundled` → `plugins/` |
| ZL Compressor | https://github.com/ZL-Audio/ZLCompressor | AGPLv3 (logos excluídos) | Sim — `zl_bundled` → `plugins/` |
| ZL Limiter | https://github.com/ZL-Audio/ZLLimiter | AGPLv3 (logos excluídos) | Sim — `zl_bundled` → `plugins/` |
| qrcodegen | https://www.nayuki.io/page/qr-code-generator-library | MIT | Sim — remoto HTTP/QR |
| libebur128 | https://github.com/jiixyj/libebur128 (v1.2.6) | MIT | Sim — FetchContent, ligado ao EXE (Analisar áudio) |
| JUCE | https://github.com/juce-framework/JUCE | AGPLv3 / comercial | FetchContent (não vendorizado em disco no git) |

Cópias locais dos textos: `Frequalizer/LICENSE.md`, `ff_meters/LICENSE.md`, `qrcodegen/NOTICE.txt` + cabeçalhos MIT.

## Pasta `third_party/` (layout)

| Pasta | Conteúdo |
|-------|----------|
| `zl_bundled/` | Bundles VST3 oficiais Windows x64 (não modificados) |
| `Frequalizer/` | Fonte + recursos do EQ built-in |
| `ff_meters/` | Módulo de medidores |
| `qrcodegen/` | Geração de QR |

Não fazem parte do tree de distribuição: clones de fonte ZL, extracções MSI, Airwindows, Monakai, sound_meter, 3D_knob_lnf.

## Nota ZL Audio (AGPLv3)

Os plugins ZL são VST3 oficiais não modificados em `zl_bundled/`, copiados para `plugins/` junto do `CueDeck.exe` (POST_BUILD, pacote portátil e MSI).

**Oferta de fonte AGPL:** repositórios oficiais [ZL-Audio](https://github.com/ZL-Audio) (ZLEqualizer, ZLCompressor, ZLLimiter) nas versões dos binários empacotados. Os logos ZL não estão cobertos pela AGPL do código.

## Não incluídos

- **Airwindows** (MIT) — não vendorado.
- **Monakai / UI kits** — não vendorados.
- Plugins VST3 instalados pelo utilizador no sistema — fora do pacote CueDeck.

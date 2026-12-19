# Licenças — CueDeck

Atualizado: 2026-12-19. Verificar novamente ao actualizar qualquer dependência.

## Produto

| Componente | Licença | Notas |
|---|---|---|
| CueDeck (código deste repositório) | **GNU Affero GPL v3.0** | Ver `LICENSE` na raiz |

## Dependências em uso

| Dependência | Local / versão | Licença | URL | Distribuição |
|---|---|---|---|---|
| **JUCE** | FetchContent **9.0.5** (`d60b7a78…`) | AGPLv3 (uso open-source) ou licença comercial JUCE | https://github.com/juce-framework/JUCE | Código + notices JUCE |
| **Steinberg VST3 SDK** | Embutido no JUCE (host) | Termos Steinberg VST3 Hosting | https://github.com/steinbergmedia/vst3sdk | Headers/SDK via JUCE; não redistribuir SDK completo à parte |
| **ASIO SDK** | Não ligado (`JUCE_ASIO=0`) | Steinberg ASIO License | Pedido à Steinberg | **Ausente** neste build |
| **Codecs** (WAV/AIFF/FLAC/Ogg/MP3) | Módulos JUCE 9.0.5 | Conforme JUCE | — | Flags CMake do alvo CueDeck |
| **Frequalizer** | `third_party/Frequalizer` | **BSD-3-Clause** | https://github.com/ffAudio/Frequalizer | Fonte + assets; EQ built-in |
| **ff_meters** | `third_party/ff_meters` | **BSD-3-Clause** | https://github.com/ffAudio/ff_meters | Módulo JUCE |
| **ZL Equalizer 2** | `third_party/zl_bundled` (binário 1.4.2) | **AGPLv3** (logos ZL excluídos) | https://github.com/ZL-Audio/ZLEqualizer | VST3 oficial → `plugins/` |
| **ZL Compressor** | `third_party/zl_bundled` (binário 0.6.1) | **AGPLv3** (logos ZL excluídos) | https://github.com/ZL-Audio/ZLCompressor | VST3 oficial → `plugins/` |
| **ZL Limiter** | `third_party/zl_bundled` (binário 0.1.0) | **AGPLv3** (logos ZL excluídos) | https://github.com/ZL-Audio/ZLLimiter | VST3 oficial → `plugins/` |
| **qrcodegen** (Nayuki) | `third_party/qrcodegen` | **MIT** | https://www.nayuki.io/page/qr-code-generator-library | QR do remoto HTTP |
| **libebur128** | FetchContent **v1.2.6** | **MIT** | https://github.com/jiixyj/libebur128 | Ligado estaticamente; Analisar áudio (EBU R128 / ITU-R BS.1770) |

Textos de licença no tree: `Frequalizer/LICENSE.md`, `ff_meters/LICENSE.md`, cabeçalhos `qrcodegen.*`, `NOTICE.txt`; ZL: textos AGPL nos repositórios ZL-Audio (binários oficiais não modificados).

## Não vendorado neste marco

Estas bibliotecas foram avaliadas ou mencionadas em investigação, mas **não** estão em `third_party/` nem no instalador:

| Nome | Licença típica | Notas |
|---|---|---|
| Airwindows | MIT (projecto Airwindows) | https://github.com/airwindows/airwindows — sem GUI rica; não empacotado |
| Monakai / kits UI de terceiros | Varia | Não vendorado no CueDeck v0.9.4 |
| 3D_knob_lnf / sound_meter | MIT / BSD (origem) | Removidos do tree de distribuição; não referenciados no CMake |

## Avisos

- “Gratuito” ≠ redistribuível sob qualquer licença. Software de referência comercial **não** é fonte de código.
- VST3 **externos** escolhidos pelo utilizador **não** vão no instalador; o projecto guarda paths/estado. Os **ZL** em `zl_bundled/` **são** redistribuídos com o CueDeck.
- Build sob AGPL (JUCE open-source) implica disponibilizar a fonte correspondente da aplicação.
- Carregar VST3 ZL **não modificados** num host não obriga, por si, a relicenciar o CueDeck; modificar ou ligar estaticamente código ZL exige cumprimento do AGPLv3.
- Se no futuro for usada licença comercial JUCE, actualizar este ficheiro e o README antes de alterar a licença do produto.

Ver também: [third_party/THIRD_PARTY_UI_LICENSES.md](../third_party/THIRD_PARTY_UI_LICENSES.md).

# Licenças — CueDeck

Data: 2026-11-12. Verificar novamente ao actualizar qualquer dependência.

## Produto

| Componente | Licença | Notas |
|---|---|---|
| CueDeck (código deste repositório) | GNU Affero GPL v3.0 | Ver `LICENSE` na raiz |

## Dependências previstas / em uso

| Dependência | Versão pinada | Licença | Distribuição | Estado |
|---|---|---|---|---|
| JUCE | 9.0.5 | AGPLv3 (uso open-source) ou comercial | Código + notices JUCE | Em uso (FetchContent) |
| Steinberg VST3 SDK | a pinar | Steinberg VST3 / proprietária com termos de host | Notices + headers conforme SDK | Pendente integração M0/M4 |
| ASIO SDK | sob pedido Steinberg | Steinberg ASIO License Agreement | Não redistribuir SDK completo sem termos | **Ausente** neste ambiente |
| libltc | a pinar | LGPL-3.0 | Compatível com AGPL se dinâmica/estática conforme LGPL | Prova M0 |
| Codecs via JUCE (WAV/AIFF/FLAC/Ogg/MP3) | via JUCE 9.0.5 | Conforme módulos JUCE activados | Documentar flags CMake | WAV em M0 |
| Frequalizer | vendor `third_party/Frequalizer` | BSD-3-Clause | Código + assets | Built-in EQ |
| ff_meters | vendor `third_party/ff_meters` | BSD-3-Clause | Módulo JUCE | Medidores |
| ZL Equalizer 2 / Compressor / Limiter | `third_party/zl_bundled` (binários oficiais) | AGPLv3 (logos ZL excluídos) | VST3 em `plugins/` junto do EXE; fonte em GitHub ZL-Audio | Built-ins empacotados |

## Avisos

- “Gratuito” ≠ redistribuível sob qualquer licença. MultiPlay e software de referência **não** são fontes de código.
- VST3 **externos** escolhidos pelo utilizador não vão no instalador; o projecto guarda paths/estado. Os ZL oficiais em `zl_bundled/` **são** redistribuídos com o CueDeck.
- Build AGPL implica disponibilizar fonte correspondente da aplicação que usa JUCE sob AGPL.
- Se no futuro for usada licença comercial JUCE, actualizar este ficheiro e o README antes de alterar a licença do produto.

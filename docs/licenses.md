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

## Avisos

- “Gratuito” ≠ redistribuível sob qualquer licença. MultiPlay e software de referência **não** são fontes de código.
- Plugins VST3 de terceiros **não** são empacotados com o CueDeck; o projecto guarda apenas estado/paths.
- Build AGPL implica disponibilizar fonte correspondente da aplicação que usa JUCE sob AGPL.
- Se no futuro for usada licença comercial JUCE, actualizar este ficheiro e o README antes de alterar a licença do produto.

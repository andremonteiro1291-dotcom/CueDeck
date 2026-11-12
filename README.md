# CueDeck

Aplicação desktop Windows x64 para operação de áudio em teatro, eventos e música ao vivo.
Disparo de cues, pads, timeline, vários masters independentes e routing para múltiplas interfaces.

**Estado:** desenvolvimento inicial (marco M0). Não é um produto completo.

## Requisitos de build

| Ferramenta | Versão verificada no ambiente de desenvolvimento |
|---|---|
| Windows | 10/11 x64 |
| CMake | 3.28+ (testado 4.3.2) |
| Compilador | MSVC / Visual Studio Build Tools 2022+ (testado VS Build Tools 2026) |
| Motor | JUCE (pin exacto via CMake FetchContent) |

## Build (MSVC)

Num *Developer PowerShell* ou após carregar o ambiente MSVC:

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
```

O executável fica em `build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe` (caminho exacto documentado em `PROGRESS.md` após o primeiro build).

## Licença

CueDeck é software livre sob **GNU Affero General Public License v3.0** (AGPLv3).
Ver [LICENSE](LICENSE) e [docs/licenses.md](docs/licenses.md) para dependências (JUCE, VST3 SDK, ASIO, etc.).

## Documentação

- [Prompt mestre](Prompt_Cursor_Audio_Show_Windows.md) — especificação
- [Arquitectura](docs/architecture.md)
- [Progresso](PROGRESS.md)
- [Rastreabilidade](REQUIREMENTS_TRACEABILITY.md)
- Mockups de referência: `docs/mockups/`

## Limitações actuais

- Hardware ASIO real ainda não certificado neste ambiente
- Funcionalidades M2–M7 (VST completo, MIDI/LTC de espetáculo, installer, etc.) por implementar
- A UI ilustrativa nos mockups **não** constitui prova de funções implementadas

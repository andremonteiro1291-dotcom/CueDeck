# PROGRESS — CueDeck

Última actualização: 2026-11-12

## Checkpoint actual

**Marco:** M0/M1 — **build Release do software verificada**.  
**Próxima tarefa exacta:** M2 — multi-device real / ASRC / benchmarks; ou enriquecer vistas Pads/Timeline conforme spec.

## Build do software

| Item | Valor |
|---|---|
| Executável | `build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe` (~6.5 MB) |
| Config | Release / MSVC x64 / JUCE 9.0.5 |
| Smoke | `CueDeck.exe --smoke` → exit 0 |
| CTest | **9/9 Passed** |

### Funcional nesta build

- UI de operação: lista de cues, masters com faders, GO / Pausa / Stop (fade 100 ms) / PANIC
- Reprodução WAV demo, save/reabrir projecto sem autoplay
- Host VST3 activo (`JUCE_PLUGINHOST_VST3=1`); botão **Editor plugin** abre editor de prova (e VST3 de sistema se existir)
- 16 vozes; Preview não soma ao PA

## Ambiente

| Item | Estado |
|---|---|
| VS Build Tools 2026 / CMake 4.3.2 | OK |
| JUCE 9.0.5 | Integrado |
| VST3 | Host via SDK embutido JUCE |
| ASIO SDK / hardware | Pendente |

## Comandos

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

## Pendências

- ASIO físico + multi-interface real (M2)
- Isolamento crash VST (M4)
- LTC hardware / libltc referência
- Vistas Pads/Timeline/Mixer completo

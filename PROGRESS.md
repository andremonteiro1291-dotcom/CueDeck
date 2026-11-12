# PROGRESS — CueDeck

Última actualização: 2026-11-12

## Checkpoint actual

**Marco:** UI de operação completa (shell + 6 vistas) integrada e **Release build OK**.  
**Próxima tarefa exacta:** M2 multi-device/ASRC; enriquecer editor timeline real; aplicar settings de buffer ao device manager.

## Build

| Item | Valor |
|---|---|
| Exe | `build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe` (~6.7 MB) |
| CTest | **9/9 Passed** |
| Janela | 1440×900 |

## Funcional nesta build

- Navegação: Cues, Pads, Timeline, Mixer, Routing, Configurações
- Topo: projecto, guardado, engine, timecode LTC visual
- Transporte fixo: GO / Pausa / Stop (fade) / PANIC
- Cues: tabela com estados + inspector (ganho/fade/waveform)
- Pads: grelha 4×3, páginas, now playing
- Timeline: multi-pista visual + playhead
- Mixer: faders, M/S, medidores peak reais
- Routing + Settings (devices/sync)
- Motor: 16 vozes, mute/solo, medidores, VST3 host + editor de prova

## Comandos

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

## Pendências

- ASIO físico / multi-interface real
- Editor não destrutivo real (M3)
- Isolamento crash VST (M4)
- LTC hardware

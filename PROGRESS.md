# PROGRESS — CueDeck

Última actualização: 2026-11-12

## Checkpoint actual

**Marco:** M0 concluído com provas offline; fatia M1 (scheduler GO + 16 vozes) implementada e testada automaticamente.  
**Próxima tarefa exacta:** Integrar Steinberg VST3 SDK pinado (`CUEDECK_WITH_VST3=1`), abrir janela de plugin de teste; depois M2 multi-device real / ASRC.

## Ambiente inventariado

| Item | Valor | Estado |
|---|---|---|
| OS | Windows 10.0.19045 x64 | OK |
| CMake | 4.3.2 | OK |
| MSVC | VS Build Tools 2026 18.5.0 / cl 19.50.35729.0 | OK |
| Windows SDK | 10.0.26100.0 | OK |
| GitHub | https://github.com/andremonteiro1291-dotcom/CueDeck (privado) | OK |
| JUCE | 9.0.5 / `d60b7a78030661574a615b586d9325ba7a7fa7dd` | Integrado (FetchContent) |
| ASIO SDK | — | **Ausente** |
| VST3 SDK | — | **Ausente** (probe honesto) |
| Hardware áudio ref. | Desconhecido | Testes ASIO físicos **pendentes** |
| MCP REA | Disponível | Não usado nesta sessão |
| UI stack | JUCE only | ADR 0001 |

## Comandos executados (evidência)

```powershell
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
```

**Resultado CTest (Release):** 8/8 Passed

| Teste | Resultado |
|---|---|
| smoke_exit_code | Passed |
| ltc_roundtrip | Passed |
| scheduler_go | Passed |
| devices_no_silent_fallback | Passed |
| vst3_probe_honest | Passed |
| project_roundtrip | Passed |
| offline_render | Passed |
| app_smoke (`CueDeck --smoke`) | Passed |

**Binário:** `build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe`

## Estados por requisito M0/M1

| Item | Estado |
|---|---|
| App abre / smoke | testado automaticamente |
| WAV fixture + render offline | testado automaticamente |
| Save/reopen projecto sem autoplay | testado automaticamente |
| Multi-interface (simulação, sem fallback) | testado automaticamente |
| LTC encode↔decode fixture | testado automaticamente (não é certificação libltc/hardware) |
| Janela VST3 real | pendente (SDK ausente; probe documentado) |
| Scheduler GO / select≠play / 16 vozes | testado automaticamente (GO+select); vozes no motor compiladas |
| ASIO físico | pendente |

## Pendências

- Pin VST3 SDK + host mínimo com editor
- Fade real no stop; Preview bus com device dedicado na callback
- libltc referência cruzada; LTC IN/OUT hardware
- M2: duas interfaces reais, ASRC, benchmarks 128/32

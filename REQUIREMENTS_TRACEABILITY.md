# REQUIREMENTS_TRACEABILITY

Data: 2026-11-12. Actualizar estado só com evidência (comando/teste).

| ID | Requisito | Módulo | Teste | Estado | Evidência |
|---|---|---|---|---|---|
| R-PLAT-01 | Windows x64, C++20, CMake/MSVC | build | configure+build Release | pendente | — |
| R-UI-01 | Stack UI única (ADR) | docs/ui | ADR 0001 | implementado | `docs/adr/0001-ui-stack-juce.md` |
| R-LIC-01 | Licenças documentadas | docs | revisão | implementado | `docs/licenses.md` |
| R-M0-01 | App abre | src/app, src/ui | smoke launch | pendente | — |
| R-M0-02 | Reproduz WAV | src/audio, src/media | fixture WAV / offline render | pendente | — |
| R-M0-03 | Guarda/reabre projecto sem autoplay | src/persistence | round-trip JSON | pendente | — |
| R-M0-04 | Protótipo multi-interface / falha explícita | src/devices | simulação ou 2 devices | pendente | — |
| R-M0-05 | Ciclo LTC offline | sync/ltc | encode→decode | pendente | — |
| R-M0-06 | Janela VST3 mínima | src/plugins | host smoke | pendente | — |
| R-BUS-01 | Preview nunca cai no PA por fallback | src/routing | matriz teste | pendente | — |
| R-CMD-01 | Select ≠ Play; GO uma vez | src/cues | unit scheduler | pendente | — |
| R-M1-01 | Scheduler + 16 vozes + masters | src/cues, src/audio | offline | pendente | — |
| R-HW-01 | ASIO físico | devices | hardware | pendente | SDK/hardware ausentes |

Estados: `pendente` | `implementado` | `compilado` | `testado automaticamente` | `testado em hardware` | `bloqueado`.

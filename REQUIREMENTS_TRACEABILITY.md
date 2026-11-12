# REQUIREMENTS_TRACEABILITY

Data: 2026-11-12. Actualizar estado só com evidência (comando/teste).

| ID | Requisito | Módulo | Teste | Estado | Evidência |
|---|---|---|---|---|---|
| R-PLAT-01 | Windows x64, C++20, CMake/MSVC | build | configure+build Release | testado automaticamente | `cmake --build --preset windows-msvc-release` OK |
| R-UI-01 | Stack UI única (ADR) | docs/ui | ADR 0001 | implementado | `docs/adr/0001-ui-stack-juce.md` |
| R-LIC-01 | Licenças documentadas | docs | revisão | implementado | `docs/licenses.md` |
| R-M0-01 | App abre | src/app, src/ui | app_smoke | testado automaticamente | CTest `app_smoke` Passed |
| R-M0-02 | Reproduz WAV / render offline | src/audio | offline_render | testado automaticamente | CTest `offline_render`; audição device = compilado (WASAPI), não ensaiada nesta máquina |
| R-M0-03 | Guarda/reabre projecto sem autoplay | src/persistence | project_roundtrip | testado automaticamente | CTest `project_roundtrip`; UI Load chama stopAll |
| R-M0-04 | Multi-interface / falha explícita | src/devices | devices_no_silent_fallback | testado automaticamente | CTest + ADR 0003; ASIO físico pendente |
| R-M0-05 | Ciclo LTC offline | src/sync | ltc_roundtrip | testado automaticamente | Fixture CueDeck 80-bit; libltc/hardware pendente |
| R-M0-06 | Janela VST3 / editor plugin | src/plugins | app + ADR 0002 | compilado / testado parcialmente | Host VST3 ON; editor de prova; scan sistema se houver plugins |
| R-M1-02 | Stop com fade | src/audio | fade_stop_math | testado automaticamente | CTest `fade_stop_math`; StopAll 100 ms |
| R-BUS-01 | Preview nunca cai no PA por fallback | src/audio | código + contrato | implementado | Callback ignora `bus.preview` no mix PA |
| R-CMD-01 | Select ≠ Play; GO uma vez | src/cues | scheduler_go | testado automaticamente | CTest `scheduler_go` |
| R-M1-01 | Scheduler + 16 vozes + masters | src/cues, src/audio | scheduler_go + AudioEngine::kMaxVoices | implementado / testado parcialmente | 16 vozes no motor; GO testado; masters no projecto demo |
| R-HW-01 | ASIO físico | devices | hardware | pendente | SDK/hardware ausentes |

Estados: `pendente` | `implementado` | `compilado` | `testado automaticamente` | `testado em hardware` | `bloqueado`.

# QA — Qualidade e validação

## Responsabilidade

Testes adequados a cada alteração; regressões; distinguir código, compilação, CTest e ensaio com hardware. Nunca declarar teste aprovado sem o executar.

## Ficheiros que controla

`tests/**`, `scripts/Run-VoiceLoadProfile.ps1`.

## Estado atual confirmado (2026-12-07)

- `ctest -C Release` → **40/40** após recompilar `cuedeck_output_routing_test`.
- QA-01 concluída: `main_component_test.cpp` valida atalhos Ctrl+1..6 do `SideNav` (já não acede a botões do `TransportBar` via `MainComponent`).
- Novo: `vst3_output_chain` (`--vst3`); SKIP 77 se não houver VST3 / `CUEDECK_TEST_VST3`.
- O aviso histórico de baseline inflacionado (2026-11-13) deixa de ser o estado actual.

## O que estes testes NÃO provam

- Hardware ASIO, duas placas, MIDI/LTC/MTC físicos.
- 128 vozes / 4 h / ausência de xruns.
- Isolamento OOP de VST3; compensação de latência; restauro de `stateXml`.

## Próximo passo

Cobrir regressões de AUDIO-04 (lock/snapshot) quando essa tarefa avançar. Não repetir builds sem alteração.

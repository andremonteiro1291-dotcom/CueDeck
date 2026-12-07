# ADR 0002 — Prova VST3 em M0/M1

- Estado: Aceite (actualizado)
- Data: 2026-11-12

## Contexto

M0 exige provar uma vista de **edit controller** (`IPlugView`). O JUCE 9 inclui o SDK VST3 embutido em `juce_audio_processors_headless/format_types/VST3_SDK` e actua como **host** (`IComponent` / `IAudioProcessor` / `IEditController`; `IConnectionPoint` via JUCE).

## Decisão

1. Activar `JUCE_PLUGINHOST_VST3=1` e `JUCE_VST3_CAN_REPLACE_VST2=0` no alvo CueDeck (`CUEDECK_WITH_VST3=ON`).
2. Disponibilizar `DemoGainProcessor` + vista de edit controller (prova de janela sempre, sem depender de módulos de sistema).
3. Inserts VST3 por master bus no Mixer (`PluginChain` / `Vst3Processor`); inventário via `PluginCatalog`.
4. Isolamento de crash (host OOP / worker) permanece em M4. **Preflight check** da app ≠ conceito VST3.

## Consequências

- Build de produto com host VST3 compilado.
- Sem módulos instalados, a prova de UI usa o edit controller interno — documentado honestamente na barra de estado.

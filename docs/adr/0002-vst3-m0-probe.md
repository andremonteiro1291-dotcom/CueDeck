# ADR 0002 — Prova VST3 em M0/M1

- Estado: Aceite (actualizado)
- Data: 2026-11-12

## Contexto

M0 exige provar uma janela de plugin. O JUCE 9 inclui o SDK VST3 embutido em `juce_audio_processors_headless/format_types/VST3_SDK`.

## Decisão

1. Activar `JUCE_PLUGINHOST_VST3=1` e `JUCE_VST3_CAN_REPLACE_VST2=0` no alvo CueDeck (`CUEDECK_WITH_VST3=ON`).
2. Disponibilizar `DemoGainProcessor` + editor (prova de janela sempre, sem depender de plugins de sistema).
3. `PluginHostController::tryOpenFirstSystemVst3` tenta abrir um VST3 em `C:/Program Files/Common Files/VST3` se existir.
4. Isolamento de crash (worker process) permanece em M4.

## Consequências

- Build de produto com host VST3 compilado.
- Sem plugins instalados, a prova de UI usa o editor interno — documentado honestamente na barra de estado.

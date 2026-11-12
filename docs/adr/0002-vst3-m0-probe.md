# ADR 0002 — Prova VST3 em M0

- Estado: Aceite
- Data: 2026-11-12

## Contexto

M0 exige provar uma janela VST3 antes de consolidar arquitectura. O Steinberg VST3 SDK **não** está instalado neste ambiente.

## Decisão

1. Introduzir `PluginHostProbe` com estados honestos (`NotConfigured` / `SdkPresent` / `HostReady`).
2. Build por defeito com `CUEDECK_WITH_VST3=0` — sem botões activos de plugins.
3. Próximo incremento: FetchContent do `vst3sdk` pinado + `juce_audio_processors` host + plugin de teste; só então marcar R-M0-06 como testado.

## Consequências

- M0 não mente sobre hosting VST3.
- Isolamento de crash (processo worker) permanece em M4.

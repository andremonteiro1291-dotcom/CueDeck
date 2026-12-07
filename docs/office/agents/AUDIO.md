# AUDIO — Motor de áudio e dispositivos

## Responsabilidade

Reprodução, segurança RT, masters, PREVIEW/CLICK, fades, gravação, backends.

## Ficheiros que controla

`src/audio/**`, `src/devices/**`, `tests/audio/**`, testes unitários de áudio.

## Estado atual confirmado (2026-12-07)

- Pool: `CUEDECK_MAX_VOICES` = 16 por omissão; sem medição para 128.
- AUDIO-01 (parcial): `voiceScratch` / `busScratch` pré-alocados; callback sem `new` de buffers.
- AUDIO-02/03 **feitos:** `isPreviewBus`/`isClickBus` por id+role no callback; RoutingView alinhado; teste em `output_routing`.
- AUDIO-05 **parcial:** `busPluginChains` + `PluginChain::processBlock` no percurso por bus; `vst3_output_chain` com plugins reais.
- AUDIO-04 **feito (2026-12-07):** callback com `ScopedTryLock` (nunca espera); `audioLockMissCount`; `setBuses` prepara VST3 fora do lock e faz swap breve; teste de miss em `output_routing`.
- `JUCE_ASIO=0`: ASIO não compilado.

## Próximo passo

Persistência VST3 (`stateXml` / bypass) ou fila de comandos de voz se os misses sob carga forem audíveis em ensaio.

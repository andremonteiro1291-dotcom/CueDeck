# PLUGINS — VST3 host

## Responsabilidade

Host VST3: descoberta de módulos, cadeias de inserts, bypass, IComponent state, latency (samples), isolamento OOP.

## Terminologia Steinberg (obrigatória)

| Termo CueDeck / JUCE | Termo VST3 |
| --- | --- |
| Host CueDeck | **host** |
| Módulo `.vst3` | plug-in / module |
| Processamento | **IComponent** + **IAudioProcessor** |
| UI do plug-in | **IEditController** / editor view (**IPlugView**) |
| Ligação processor↔controller | **IConnectionPoint** (hoje via JUCE; sem OOP) |
| Bus principal estéreo | audio **bus** kMain, **channel** count = 2 |
| Sidechain | bus kAux (desactivado no host actual) |
| Bypass do insert no CueDeck | host bypass (`enabled`) — distinto de parâmetro **kIsBypass** |
| Estado guardado | **IComponent** getState/setState → `stateXml` |
| Latency | **IAudioProcessor::getLatencySamples** (samples) |
| Sample rate / bloco | ProcessSetup / `prepareToPlay` |
| Preflight check | **só** verificação de arranque da app — **não** é conceito VST3 |

## Ficheiros

`src/plugins/**`, `src/audio/PluginChain.*`, `tests/unit/vst_*`, `tests/audio/vst3_output_chain_test.cpp`, coordenação com Mixer/`FxRackPanel`.

## Estado actual confirmado (2026-12-07)

- Processamento real por master bus: `Vst3Processor` + `PluginChain` no `AudioEngine` (IAudioProcessor via JUCE).
- UI de inserts **só** no **Mixer** (`FxRackPanel` + janela flutuante); inventário `PluginCatalog` / KnownPluginList.
- Settings: separadores Geral / Áudio / MIDI / Remoto / Sync — sem controlos de cadeia VST3.
- Persistência: path, name, `enabled` (bypass host), `stateXml` (IComponent state) aplicados no load.
- Sem isolamento OOP; sem compensação de latency entre master buses.
- Teste `vst3_output_chain` prova alteração de áudio com módulos VST3 instalados.
- `RoutingView` = patch de saídas do **host** (dispositivo/canais), não `IComponent::getRoutingInfo`.
- `PreflightService` = **preflight check** da app, não API de plug-in.

## Próximo passo

Compensação de latency entre buses; isolamento fora de processo quando o host OOP existir; parâmetros IEditController além do estado binário.

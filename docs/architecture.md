# Arquitectura CueDeck

Data: 2026-11-12 • Marco: M0

## Resumo

CueDeck é uma aplicação desktop Windows x64 offline. O motor de áudio e a UI usam **JUCE 9.0.5** (stack única; ver ADR 0001). A lógica de domínio (cues, projeto, routing) vive fora dos componentes visuais.

## Módulos

| Pasta | Responsabilidade |
|---|---|
| `src/app` | Arranque, ciclo de vida, wiring de serviços |
| `src/audio` | `AudioEngine`, vozes, buses, render offline |
| `src/devices` | Endpoints ASIO/WASAPI, falhas, latência declarada |
| `src/routing` | Matriz lógica → canais físicos |
| `src/cues` | Definições, scheduler, GO, transições |
| `src/media` | Biblioteca, cache PCM/waveform, importação |
| `src/plugins` | Scanner/host VST3 (M4) |
| `src/persistence` | `ProjectStore`, schema de projecto |
| `src/control` | MIDI/OSC/comandos (M5) |
| `src/ui` | Janelas JUCE, tokens visuais, docks |
| `src/diagnostics` | Preflight, logs, medição |

## Fluxo de dados

```
UI / atalhos → CommandDispatcher → CueScheduler / ProjectStore
CueScheduler → PlaybackVoice(s) → BusGraph → RoutingMatrix → DeviceEndpoint(s)
ClockCoordinator → CueScheduler (amostra / timecode)
MediaCache → PlaybackVoice (PCM)
```

## Threads

- **Message/UI thread:** JUCE message loop; nunca chama trabalho RT bloqueante longo.
- **Audio callback thread:** só leitura de buffers pré-carregados, DSP, escrita em outputs. **Proibido:** alocar, locks não-RT, I/O de disco, UI, JSON.
- **Worker threads:** decode, waveform, scan de plugins, export — comunicam via filas lock-free / message thread.

## Contratos

Ver `docs/contracts/` e headers em `src/` com o mesmo nome lógico:

- Project schema (JSON)
- Clock (sample time, LTC/MTC state)
- Commands (GO, Stop, Panic, PlayCue, …)
- Graph IDs (BusId, DeviceEndpointId, VoiceId)

## Metas de escala (não garantias universais)

- M1: 16 vozes, masters mínimos (PA, Preview, …)
- Meta final a medir: 128 vozes / 32 masters @ 48 kHz, buffer 256 — publicar perfis em `docs/PROGRESS.md`

## Limitações M0

- Uma stack de UI (JUCE); Qt rejeitado para o produto
- Multi-interface: protótipo; certificação ASIO física pendente de hardware
- Isolamento de crash VST: M4

# Pesquisa de projectos e dependências

Consulta: 2026-11-12. Actualizar versão/commit/licença antes de cada integração.

| Projecto | URL | Versão/commit | Licença (verificar) | Plataforma | Papel | Decisão | Razão |
|---|---|---|---|---|---|---|---|
| JUCE | https://github.com/juce-framework/JUCE | **9.0.5** / `d60b7a78030661574a615b586d9325ba7a7fa7dd` | AGPLv3 / comercial | Win/macOS/Linux | Motor, devices, UI, VST3 host | **Integrar** | Stack única; CMake oficial; ASIO/WASAPI |
| Tracktion Engine | https://github.com/Tracktion/tracktion_engine | — | GPL/comercial + JUCE | multi | Clips/timeline | **Referência** (M3) | Evitar dois motores sobrepostos em M0 |
| libltc | https://github.com/x42/libltc | a pinar em M0 LTC | LGPL-3.0 | multi | Encoder/decoder LTC | **Integrar** (prova M0) | Referência estável; testes offline |
| ltc-tools | https://github.com/x42/ltc-tools | — | GPL | multi | Vectores LTC | **Referência** | Comparação de testes |
| Qt 6 QDockWidget | https://doc.qt.io/qt-6/qdockwidget.html | — | LGPL/comercial | multi | Docking | **Rejeitar** (produto) | ADR 0001: um event loop |
| Qt ADS | https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System | — | LGPL | multi | Docking avançado | **Rejeitar** | Depende de Qt |
| PortAudio | https://github.com/PortAudio/portaudio | — | MIT | multi | Backends | **Rejeitar** (por agora) | JUCE cobre ASIO/WASAPI |
| Windows MIDI Services | https://github.com/microsoft/MIDI | — | MIT | Win | MIDI moderno | **Referência** (M5) | Fallback WinMM via JUCE |
| Qtractor | https://github.com/rncbc/qtractor | — | GPL | Linux | Sequenciador | **Referência UX** | Não é base Windows |
| MultiPlay | https://www.da-share.com/software/multiplay/ | — | Proprietário gratuito | Win | Cues | **Referência UX** | Sem código; não copiar assets |
| Steinberg VST3 SDK | https://github.com/steinbergmedia/vst3sdk | a pinar | Steinberg VST3 License | multi | Hosting | **Integrar** (prova M0/M4) | Obrigatório para VST3 |
| ASIO SDK | Steinberg | sob pedido | Steinberg ASIO | Win | Driver ASIO via JUCE | **Integrar** quando disponível | Ausente neste PC (2026-11-12) |
| REA | https://github.com/morluto/rea | MCP local | — | — | Diagnóstico | **Referência** | Usar só em tarefas delimitadas |

## Notas

- Não clonar dependências indiscriminadamente.
- ASIO SDK e hardware físico: **pendente** neste ambiente.
- REA: namespace MCP `user-rea` disponível; não inventar resultados de engenharia reversa.

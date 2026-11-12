# Contratos de agentes — expansão UI CueDeck

Coordenador: integra CMake, `MainComponent`, `AppSession`, build e commits.
Não editar os mesmos ficheiros em paralelo.

| Agente | Ficheiros permitidos | Entrega |
|---|---|---|
| Motor | `src/audio/*` (excepto OfflineRenderer se não necessário) | Medidores peak por bus, vozes com label/progresso, mute bus |
| Domínio Pads/Cues | `src/cues/*`, `src/persistence/ProjectStore.*` (só campos pads + metadados cue) | PadBank, duração/cor/fade na cue |
| Shell UI | `src/ui/AppShell.*`, `src/ui/TopBar.*`, `src/ui/SideNav.*`, `src/ui/TransportBar.*`, `src/ui/LookAndFeelTokens.h` | Navegação + chrome |
| Vista Cues | `src/ui/views/CuesView.*`, `src/ui/views/CueInspector.*` | Tabela + inspector |
| Vista Pads | `src/ui/views/PadsView.*` | Grelha + now playing |
| Vista Timeline/Mixer/Routing/Settings | `src/ui/views/TimelineView.*`, `MixerView.*`, `RoutingView.*`, `SettingsView.*` | Painéis funcionais |

`src/ui/MainComponent.*` e `CMakeLists.txt` — **só coordenador**.
`src/app/Main.cpp` — só coordenador.

Tokens: fundo `#11151B`, painéis `#1B222C`, superfícies `#252E3A`, bordas `#354152`, texto `#EEF2F6`, secundário `#A9B5C4`, ciano `#39BFD0`, verde `#54C78A`, âmbar `#E6B45D`, vermelho `#E36969`. UI em pt-PT.

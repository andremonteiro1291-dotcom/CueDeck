# Wave 2 — agentes (anti-pinga)

> **Atualização 2026-11-13:** documento histórico. Os IDs de sessão abaixo **não são retomáveis** — a ferramenta devolve `Subagent ... not found`. A organização ativa está em [`docs/office/README.md`](../office/README.md) e a propriedade de ficheiros em [`agent_file_ownership.md`](agent_file_ownership.md).

| Agente | ID (sessão) | Pastas | Meta |
|---|---|---|---|
| Media | 7b18db00… | `src/media/*`, ProjectStore demo, PadBank | Biblioteca + import + WAV distintos |
| Engine | f94c4612… | AudioEngine, CommandDispatcher, CueScheduler | Gain/fade play + apply device |
| Editor | e399a7de… | ClipRegion, EditDocument, TimelineView | Timeline com clips reais |
| Sync | 98cc0ea7… | TimecodeClock, MidiCommandRouter, sync/tests | TC + MIDI → GO/Stop/Panic |

Coordenador: `AppSession`, `MainComponent`, `CMakeLists.txt`, integração e build.
Não editar os mesmos ficheiros em paralelo.

## Estado destes IDs

Os quatro IDs foram registados numa sessão anterior. Tentativas de retoma entre sessões falham. Não repetir a tentativa: o resultado já está documentado em `docs/office/README.md`.

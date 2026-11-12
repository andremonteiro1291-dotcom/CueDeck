# Wave 2 — agentes (anti-pinga)

| Agente | ID (sessão) | Pastas | Meta |
|---|---|---|---|
| Media | 7b18db00… | `src/media/*`, ProjectStore demo, PadBank | Biblioteca + import + WAV distintos |
| Engine | f94c4612… | AudioEngine, CommandDispatcher, CueScheduler | Gain/fade play + apply device |
| Editor | e399a7de… | ClipRegion, EditDocument, TimelineView | Timeline com clips reais |
| Sync | 98cc0ea7… | TimecodeClock, MidiCommandRouter, sync/tests | TC + MIDI → GO/Stop/Panic |

Coordenador: `AppSession`, `MainComponent`, `CMakeLists.txt`, integração e build.
Não editar os mesmos ficheiros em paralelo.

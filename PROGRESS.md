# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `513e427` — Pads help · Settings Espetáculo · preflight nº · mapa MIDI · docs 33.

Build Release + **33/33** CTest. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue nesta continuação overnight

SideNav Timeline · TC honesto · Ctrl+. · tooltips · MidiSend OUT · LEIA-ME · diagnóstico alargado · ClipRegion · Pads help · Settings lock · preflight cueId/nº vazio · mapa MIDI ordenado · docs

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

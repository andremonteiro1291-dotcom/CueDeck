# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `dc7bdfb` — Timeline Dividir · inspector hints · SideNav tooltips · preflight cueIds · filtro vazio.

Build Release + **33/33** CTest. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue nesta continuação overnight

SideNav Timeline/tooltips · TC honesto · Ctrl+. · MidiSend OUT · LEIA-ME · diagnóstico · ClipRegion · Pads · Settings lock · preflight nº/cueId · mapa MIDI · Timeline só Dividir · inspector All/OSC/Snapshot · filtro vazio

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

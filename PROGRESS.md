 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `4f5606e` — sync cosmético · preflight→cue · Wait countdown · religar · notas · transporte All.

Build Release + **32/32** CTest. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue nesta continuação overnight

Timeline Espetáculo · cor · título * · Ctrl+P · TSV · saída suja · mapa MIDI · diagnóstico · Pause/Rearmar · scroll standby · Learn Arm · notas · Stop/Pause/Resume All · religar pasta · Wait countdown · preflight→cue · sync Fonte/fps só leitura

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

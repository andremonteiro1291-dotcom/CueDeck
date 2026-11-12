# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** (actualizar após commit) — diagnóstico alargado · ClipRegion CTest · SideNav Timeline · TC honesto · Ctrl+.

Build Release + **33/33** CTest. Pacote portátil regenerado. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue nesta continuação overnight

Timeline Espetáculo · cor · título * · Ctrl+P · TSV · Pause/Rearmar · Learn Arm · notas · Stop/Pause/Resume All · religar · Wait countdown · tooltips · SideNav Timeline · TC sem LOCK falso · Ctrl+. Stop · preflight MidiSend OUT · LEIA-ME · diagnóstico (caminho/VST/ASRC/TC) · teste ClipRegion

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

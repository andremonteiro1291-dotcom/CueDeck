 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `a18dc6d` — Wait countdown · religar pasta · notas · Stop/Pause/Resume · Pause/Rearmar · Arm Standby.

Build Release + **32/32** CTest. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue nesta continuação overnight

Timeline Espetáculo · cor · título * · Ctrl+P · TSV · saída suja · mapa MIDI · diagnóstico · snapshots órfãos · Ctrl+Space/R · scroll standby · Learn Arm · notas · Stop/Pause/Resume All · religar pasta · Wait countdown UI

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

### Próximas fatias só-software (fila)

Salto preflight→cue · mais polish operador

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

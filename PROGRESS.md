 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `df766c6` — notas · Stop/Pause/Resume All · Pause/Rearmar · Arm Standby · mapa MIDI · cor · saída suja.

Build Release + **32/32** CTest. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue nesta continuação overnight

Timeline Espetáculo · cor · título * · Ctrl+P · TSV · saída suja · mapa MIDI · diagnóstico · snapshots órfãos · Ctrl+Space/R · scroll standby · Learn Arm · notas · Stop/Pause/Resume All

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

### Próximas fatias só-software (fila)

Religar media com pasta · countdown Wait · salto preflight→cue

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

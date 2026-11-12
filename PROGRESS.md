 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `a8dfe28` — Pause/Rearmar · scroll standby · Learn Arm Standby · mapa MIDI · cor · saída suja · Ctrl+P.

Build Release + **32/32** CTest. Pacote portátil regenerável. MSI exit 2 sem WiX. Sem certificação de hardware.

### Entregue nesta continuação overnight

Timeline Espetáculo · cor RRGGBB · título * · Ctrl+P · TSV Cor · saída suja · mapa MIDI · diagnóstico MIDI/dirty · preflight snapshots órfãos · Ctrl+Space Pause · R Rearmar · autoscroll standby · Learn Arm Standby

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (precisa WiX) · multi-cue-list MSC · OSC real · plugins em snapshot

### Próximas fatias só-software (fila)

Notas por cue · religar media com pasta · cues Stop All/Pause All na lista · countdown Wait · salto preflight→cue

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

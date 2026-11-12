# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `22fedb8` — Carregar demo; Ctrl+S/O; Snapshot auto-link; preflight MidiSend/TC; MMC.

Build Release + **32/32** CTest. Pacote portátil regenerado periodicamente. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot capture/remove/auto-link · MSC Q_list · MMC · MidiSend note/noteoff/cc/pc/pb/cp/kp · Fade/Timecode insert · mediaPath UI · Guardar como / Reabrir / demo · Ctrl+S/O · limpar recentes · prune · Espetáculo mute/solo · preflight alargado · vswhere · docs/limitacoes.md

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot · MMC locate

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `ee9a780` — preflight MidiSend/Timecode; aftertouch; Guardar como/Reabrir; MMC; limitações.

Build Release + **32/32** CTest. Pacote portátil inclui `limitacoes.md`. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot · MSC Q_list · MMC · MidiSend note/noteoff/cc/pc/pb/cp/kp · Fade/Timecode/Snapshot · mediaPath UI · Guardar como / Reabrir · limpar recentes · prune · Espetáculo mute/solo · preflight alargado · Check-WindowsToolchain vswhere · docs/limitacoes.md

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot · MMC locate

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

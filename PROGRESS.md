# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `1659bb2` — mediaPath editável; prune órfãos; MMC; limitações; atalhos Snapshot/Fade/MidiSend/Timecode.

Build Release + **32/32** CTest. Pacote portátil inclui `limitacoes.md`. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot capture/remove · MSC Q_number/Q_list · MMC · Fade/MidiSend/Timecode insert + mediaPath UI · LTC fixture · Espetáculo mute/solo sync · Ctrl+Shift+X/S/F/M/C · reorder membros · edit Nº · preflight duplicate/orphan · docs/limitacoes.md

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot · MMC locate

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

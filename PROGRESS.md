# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `2ba4b64` — MMC STOP/PLAY/PAUSE; limitacoes.md; Snapshot/Fade shortcuts; cue Nº.

Build Release + **32** CTest (incl. mmc_decoder). Pacote portátil regenerado periodicamente. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot · MSC Q_number/Q_list · MMC mínimo · Fade · LTC fixture · Espetáculo mute/solo · Ctrl+Shift+X/S/F · reorder membros · edit Nº · preflight duplicate-number · docs/limitacoes.md

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot · MMC locate

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

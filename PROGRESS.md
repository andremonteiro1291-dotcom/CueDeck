# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `0e36f47` — número de cue editável; preflight duplicate-number; MSC Q_list; reordenar membros.

Build Release + **31/31** CTest. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot · MSC Q_number/Q_list · Fade · LTC fixture · Espetáculo mute/solo sync · Ctrl+Shift+X · reorder membros · edit Nº · preflight group.empty + cue.duplicate-number

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

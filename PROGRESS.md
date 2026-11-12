# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `a1c66f2` — sync gains ao sair de Espetáculo + atalhos + Snapshot/Fade/MSC.

Build Release + **31/31** CTest OK. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot recall/captura · MSC Q_number · Fade ramp · LTC OUT fixture · Espetáculo/Ensaio · atalhos lista · sync gains ao sair de Espetáculo · `Check-WindowsToolchain.ps1` · demo 09–12

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

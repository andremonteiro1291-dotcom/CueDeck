# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `69c1882`+ — atalhos preparação + Snapshot/Fade/MSC/LTC OUT fixture.

Build Release + **31/31** CTest OK. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot recall/captura · MSC Q_number · Fade ramp · LTC OUT fixture · Espetáculo/Ensaio · atalhos Delete/Ctrl+D/N/W/M/T/R · Alt+↑↓ · demo 09–12 · preflight snapshot · `Check-WindowsToolchain.ps1`

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente no PATH) · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

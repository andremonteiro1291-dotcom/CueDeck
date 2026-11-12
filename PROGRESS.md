# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** (ver `git log -1`) — Ctrl+N/D/W · Ensaio · Snapshot/Fade/MSC/LTC OUT fixture · Espetáculo.

Build Release + **31/31** CTest OK. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

- Snapshot recall + captura (gains) · MSC GO + Q_number · Fade ramp
- Bloqueios Espetáculo · Ensaio arma standby · Ctrl+D/N/W
- LTC OUT fixture · demo 09–12 · preflight snapshot · labels UI

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX não está no PATH) · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `08ffe4a` — Duplicar cue Ctrl+D; Ensaio arma standby; Snapshot/Fade/MSC/LTC OUT fixture.

Build Release + **31/31** CTest OK. Pacote portátil regenerado nesta sessão. Sem certificação de hardware. Coordenador a solo (agente principal Composer).

### Entregue nesta continuação overnight

Snapshot recall/captura · MSC Q_number · bloqueios Espetáculo · Fade ramp · LTC OUT fixture · Ensaio saltar · Ctrl+D · demo 09–12 · preflight snapshot · labels UI

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI VM · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

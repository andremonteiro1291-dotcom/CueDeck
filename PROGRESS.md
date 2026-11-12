# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `2ea4841`+ — Snapshot/Fade/MSC/LTC OUT fixture/Espetáculo/preflight.

Build Release + **31/31** CTest OK. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (`Composer` / agente principal).

### Entregue nesta continuação overnight (commits recentes)

- Snapshot recall + captura (gains) · MSC GO + Q_number · bloqueios Espetáculo
- Fade bus ramp · demo 09–12 · LTC OUT `renderLtcAudioFrame` · labels UI · preflight snapshot

### Ainda por fazer (precisa hardware ou fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC no motor · Stems cursor · 128 vozes + 4 h · MSI VM · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

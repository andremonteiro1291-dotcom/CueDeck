# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** (pós-commit) — LTC OUT fixture (`renderLtcAudioFrame`) + Fade/demo/Espetáculo.

Build Release + **31/31** CTest OK. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo.

### Entregue nesta continuação overnight

- Snapshot recall/captura · MSC Q_number · bloqueios Espetáculo · Fade ramp · demo 09/10
- `renderLtcAudioFrame` (biphase-mark) + `praticas-ltc-out.md`

### Ainda por fazer (precisa hardware ou fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico · bus TC no motor · Stems cursor · 128 vozes + 4 h · MSI VM · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

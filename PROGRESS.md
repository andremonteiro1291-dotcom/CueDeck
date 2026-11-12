# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** (pós-commit) — Fade de bus com rampa + bloqueios Espetáculo completos.

Build Release + **31/31** CTest OK. Sem certificação de hardware. Coordenador a solo.

### Entregue nesta continuação overnight

- Snapshot recall/captura (gains)
- MSC GO + Q_number
- Bloqueios Espetáculo (delete/rename/grupos/região/duração/saída/timeline)
- Cue Fade com `fadeBusGainDb` (rampa linear por bloco)

### Ainda por fazer (precisa hardware ou fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico · Stems cursor · 128 vozes + 4 h · MSI VM + assinatura · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** (pós-commit) — Snapshot capture + MSC Q_number.

Build Release + **31** CTest OK. Sem certificação de hardware. Coordenador a solo.

### Entregue nesta continuação overnight

- Snapshot recall (só gains de bus) + persistência + cue demo 09
- Captura de snapshot (Definições → Geral) a partir dos faders vivos
- MSC Sound GO com `Q_number` → arma `cue.number` e dispara
- Docs/manual/rastreio alinhados

### Ainda por fazer (precisa hardware ou fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico · Stems cursor · 128 vozes + 4 h · MSI VM + assinatura · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

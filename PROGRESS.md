# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `a4cc4d5` — Preflight «sem avisos» · TimecodeClock · manual Configurações · **35/35** CTest.

Build Release. Pacote portátil regenerável. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue overnight (resumo)

UI/preflight/docs honestos · Mixer live Espetáculo · TC sem LOCK falso · Ctrl+. · diagnóstico alargado · ClipRegion + EditDocument + TimecodeClock CTests · LEIA-ME 35

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

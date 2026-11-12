# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `9ee6e49` — tooltips Mixer dock · Preflight «sem avisos» · TimecodeClock · **35/35** CTest.

Build Release. Pacote portátil regenerável. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue overnight (resumo)

UI/preflight/docs honestos · Mixer live Espetáculo · TC sem LOCK falso · Ctrl+. · diagnóstico · ClipRegion + EditDocument + TimecodeClock · LEIA-ME 35 · equipa em keep-shipping

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

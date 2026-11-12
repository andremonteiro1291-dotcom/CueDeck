# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `75c4bd0` — Solo SIP · Fade inspector · stub Timeline · VST note · 33 CTests.

Build Release + **33/33** CTest. Sem certificação de hardware. MSI exit 2 sem WiX.

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

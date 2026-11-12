# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `9926b9c` — tooltips utilitários · polish pt-PT · EditDocument · Mixer live · **34/34** CTest.

Build Release. Pacote portátil regenerável. Sem certificação de hardware. MSI exit 2 sem WiX.

### Entregue overnight (software honesto)

SideNav Timeline/tooltips · TC sem LOCK falso · Ctrl+. Stop · MidiSend OUT preflight · diagnóstico (caminho/VST/ASRC/TC) · ClipRegion + EditDocument CTests · Pads/Settings/Biblioteca Espetáculo · Mixer live overlay · Timeline só Dividir · inspector hints · Solo SIP · Preflight cueIds · empty states · LEIA-ME/manual/limitacoes

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

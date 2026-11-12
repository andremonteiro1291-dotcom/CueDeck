# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** (push a seguir) — MSC Q_list honesto (só lista 1); Espetáculo mute/solo; Ctrl+Shift+X.

Build Release + CTest. Pacote portátil regenerado periodicamente. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Snapshot recall/captura · MSC Q_number + Q_list (recusa ≠1) · Fade ramp · LTC OUT fixture · Espetáculo/Ensaio · sync gains/mute/solo · faders sem dirty em show · atalhos lista (Group/Playlist + Ctrl+Shift+X) · Preflight group.empty · Check-WindowsToolchain · demo 09–12

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

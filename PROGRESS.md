# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** ver `git log -1`. Build Release + **31/31** CTest OK. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

| Área | Estado |
| --- | --- |
| Snapshot recall + captura | só gains de bus |
| MSC Sound + Q_number | feito (sem Q_list) |
| Fade bus ramp | `fadeBusGainDb` |
| LTC OUT | fixture áudio (sem bus TC) |
| Espetáculo | bloqueios + sync gains ao sair |
| Ensaio | select → standby |
| Atalhos lista | Delete, Ctrl+D/N/W/M/T/R/G/L, Ctrl+Shift+G, Alt+↑↓ |
| Toolchain | `Check-WindowsToolchain.ps1` (WiX ausente) |

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

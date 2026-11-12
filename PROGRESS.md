 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `a7b4a1d` — Espetáculo hints (Pads/Settings/Inspector/Mixer/Routing) · atalhos · .bak · filtro · MMC/MSC · preflight.

Build Release + **32/32** CTest. Pacote portátil regenerado. MSI exit 2 sem WiX. Sem certificação de hardware. Coordenador a solo.

### Entregue nesta continuação overnight

Ctrl+1…6 · Ctrl+E/Ctrl+Shift+D · filtro · restaurar .bak · MMC/MSC recusas · preflight · avisos Espetáculo em Mixer/Routing/Inspector/Pads/Settings · bloquear Aplicar · gitignore · diagnóstico · Check-WindowsToolchain

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (precisa WiX) · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
.\scripts\Build-CueDeckMsi.ps1
```

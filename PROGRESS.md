 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `2b3c428` — Mixer Espetáculo · Ctrl+1…6/E/Shift+D · restaurar .bak · filtro · MMC/MSC · preflight · diagnóstico.

Build Release + **32/32** CTest. Pacote portátil regenerado. MSI: WiX ausente → exit 2. Sem certificação de hardware.

### Entregue nesta continuação overnight

Ctrl+1…6 · Ctrl+E/Ctrl+Shift+D · filtro/Enter/Esc/Ctrl+J · restaurar .bak · copiar caminho · MMC/MSC recusas · preflight alargado · Mixer aviso Espetáculo · diagnóstico · Check-WindowsToolchain · transporte Nº·tipo—nome

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (precisa WiX) · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
.\scripts\Build-CueDeckMsi.ps1   # exit 2 sem WiX
```

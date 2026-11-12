 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `02ce792` — Ctrl+1…6 vistas · restaurar .bak · Ctrl+E · MMC/MSC · filtro · preflight · diagnóstico.

Build Release + **32/32** CTest. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

Ctrl+1…6 vistas · filtro Ctrl+F/Enter/Esc/Ctrl+J · Ctrl+E folha cues · copiar caminho · restaurar .bak · MMC/MSC recusas · preflight alargado · Espetáculo status · diagnóstico · Check-WindowsToolchain · TopBar cues/vozes · transporte Nº·tipo—nome

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

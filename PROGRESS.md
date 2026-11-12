 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `424724b` — MSC Q_path/Lighting · filtro/Enter/Ctrl+J · folha cues · preflight alargado · diagnóstico rico · toolchain check.

Build Release + **32/32** CTest. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

filtro Ctrl+F + Enter Nº · Ctrl+J standby · folha cues TSV · MMC LOCATE · MSC Lighting/Q_path recusados · preflight Osc/Stems/Wait/Fade/disco/dupes · Espetáculo status · transporte Nº—nome · diagnóstico projecto/modo · Check-WindowsToolchain HEAD/exe · TopBar cues/vozes · docs/limitacoes.md

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot · MMC shuttle

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

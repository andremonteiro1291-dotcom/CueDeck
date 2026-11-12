 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `545b288` — filtro/Enter/Ctrl+J · folha cues · MMC LOCATE · preflight Osc/Stems/Wait/Fade · Espetáculo status.

Build Release + **32/32** CTest. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

filtro Ctrl+F + Enter Nº · Ctrl+J standby · folha cues TSV · MMC LOCATE recusado · preflight clocks/media/Wait/Fade/Osc/Stems/disco · Espetáculo status preflight · transporte Nº—nome · TopBar cues/vozes · makeBlankProject · MSC/MMC · MidiSend · Guardar como · docs/limitacoes.md

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot · MMC shuttle

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

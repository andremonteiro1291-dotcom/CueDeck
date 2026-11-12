 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `185cfc1` — MMC FF/Record recusados · Esc limpa filtro · MSC Q_path · folha cues · preflight alargado.

Build Release + **32/32** CTest. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal).

### Entregue nesta continuação overnight

filtro Ctrl+F/Enter/Esc/Ctrl+J · folha cues · copiar caminho · MMC LOCATE/FF/Rewind/Record/Deferred · MSC Lighting/Q_path · preflight Osc/Stems/Wait/Fade/disco/dupes · Espetáculo status · diagnóstico rico · Check-WindowsToolchain · TopBar cues/vozes · transporte Nº—nome

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente) · multi-cue-list MSC · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Check-WindowsToolchain.ps1
```

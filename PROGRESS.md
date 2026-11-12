 PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `6309bb5` — cor na lista · título sujo · Ctrl+P preflight · mapa MIDI · confirmar saída · Timeline Espetáculo.

Build Release + **32/32** CTest. Pacote portátil regenerável. MSI exit 2 sem WiX. Sem certificação de hardware.

### Entregue nesta continuação overnight

Timeline Espetáculo · Inspector cor RRGGBB · título janela * /Espetáculo · preflight nomes vazios · Ctrl+P Preflight · folha TSV com Cor · confirmar saída suja · export mapa MIDI · avisos Espetáculo · atalhos · .bak · MMC/MSC · diagnóstico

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

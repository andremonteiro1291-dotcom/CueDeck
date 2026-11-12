# Práticas MIDI Machine Control (MMC) — CueDeck

Data: 2026-11-12

Consulta mínima para MMC Stop/Play/Pause. Base: MMA MIDI Machine Control. Não inventa hardware.

## Estrutura

`F0 7F <device> 06 <command> F7` (dados JUCE sem F0/F7).

## Decisões

### Adoptar

- STOP (`01`) → StopAll.
- PAUSE (`09`) → PauseAll.
- PLAY (`02`) → `resumeAll` apenas (vozes pausadas).

### Rejeitar

- PLAY como GO de cue (perigo em show).
- Locate (`44`), Fast Forward (`04`), Rewind (`05`), Record (`06`–`08`), Deferred Play (`03`):
  reconhecidos e **recusados** com estado honesto; sem transporte nem GO.

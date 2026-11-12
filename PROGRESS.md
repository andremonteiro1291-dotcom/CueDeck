# PROGRESS — CueDeck

Última actualização: 2026-11-12

## Checkpoint actual

**Build Release com media real distinta, importação, gain/device apply, timeline EditDocument, TC/MIDI.**  
**Próxima:** M2 multi-ASIO físico; editor ripple/split completo; host VST isolado.

## O que deixou de ser “só um bip”

- 16 WAV demo distintos em `assets/demo/` (ambiente, abertura, voz, temas, pads…)
- Cues 01–08 e pads mapeados a ficheiros diferentes
- Botão **Importar áudio** (WAV/AIFF/FLAC/MP3/OGG → `assets/demo/imported/`)
- GO aplica `gainDb` da cue; Settings **Aplicar** chama `applyDeviceSetup`
- Timeline alimentada por `EditDocument` (clips não destrutivos)
- TimecodeClock + MidiCommandRouter (Note C3=GO…)

## Validação

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

Usar **GO** / pads — deve ouvir-se conteúdo diferente por cue, não um sine único.

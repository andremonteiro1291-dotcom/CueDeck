# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

HEAD a actualizar após falha do PA isolada + MIDI Learn GO. Build Release e CTest (≥17).

**Feito nesta noite (continuação):**

- Preflight avisa quando a entrada MIDI não abre.
- Escolha de entrada MIDI nas Definições; `midiInputDeviceId` / `midiInputDeviceName` no JSON; sem substituir a porta pedida por outra.
- `REQUIREMENTS_TRACEABILITY.md` (M0–M7).
- Teste `voice_pool_limit` (tecto 16 documentado; não é perfil de dispositivo).
- Scripts `Run-VoiceLoadProfile.ps1` e `Package-CueDeckPortable.ps1`.
- Pesquisa ASRC em `docs/research/praticas-asrc.md`.
- Contadores atómicos de overflow/underflow na FIFO secundária.
- ASRC mínimo por ocupação (`AsrcOccupancyController`: salto/repetição ≤2 frames/bloco) — ainda sem interpolador de qualidade.
- PA: `audioDeviceStopped` marca dispositivo perdido, libera vozes, pára gravação, sem fallback; preflight bloqueia; `playFile` recusa.
- MIDI Learn mínimo para o comando GO (nota ou CC); a pressão que ensina não dispara.

**Ainda por fazer:** interpolador ASRC de qualidade + laço medido; VST fora de processo; LTC/MTC físico; cursor Stems; Learn para Stop/Panic/Pause e persistência dos bindings; 128 vozes medidas; MSI/assinatura; ensaio de carga 4 h. Não certificar hardware.

Os chats fixos esgotaram o limite de uso; o coordenador continua sozinho com a mesma identidade nos commits.

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Run-VoiceLoadProfile.ps1
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe
```

## Próxima tarefa exacta

Persistir bindings MIDI Learn no projecto; Learn para Stop/Panic/Pause; interpolador ASRC no caminho secundário.

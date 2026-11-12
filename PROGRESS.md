# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

HEAD a actualizar após picker MIDI + rastreio + contadores da ponte secundária. Build Release e CTest (incl. `voice_pool_limit`).

**Feito nesta noite (continuação):**

- Preflight avisa quando a entrada MIDI não abre.
- Escolha de entrada MIDI nas Definições; `midiInputDeviceId` / `midiInputDeviceName` no JSON; sem substituir a porta pedida por outra.
- `REQUIREMENTS_TRACEABILITY.md` (M0–M7).
- Teste `voice_pool_limit` (tecto 16 documentado; não é perfil de dispositivo).
- Scripts `Run-VoiceLoadProfile.ps1` e `Package-CueDeckPortable.ps1`.
- Pesquisa ASRC em `docs/research/praticas-asrc.md`.
- Contadores atómicos de overflow/underflow na FIFO secundária.
- ASRC mínimo por ocupação (`AsrcOccupancyController`: salto/repetição ≤2 frames/bloco) — ainda sem interpolador de qualidade.

**Ainda por fazer:** interpolador ASRC de qualidade + laço medido; VST fora de processo; LTC/MTC físico; cursor Stems; 128 vozes medidas no PC de referência; MSI/assinatura; ensaio de carga 4 h. Não certificar hardware.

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

Substituir salto/repetição por interpolador limitado no caminho secundário; medir deriva com duas placas; só depois subir `CUEDECK_MAX_VOICES` com perfil.

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

HEAD a actualizar após feedback MIDI GO + anti-loop. Build Release e CTest (≥21).

**Feito nesta noite (continuação):**

- Preflight avisa quando a entrada MIDI não abre.
- Escolha de entrada MIDI nas Definições; `midiInputDeviceId` / `midiInputDeviceName` no JSON; sem substituir a porta pedida por outra.
- `REQUIREMENTS_TRACEABILITY.md` (M0–M7).
- Teste `voice_pool_limit` (tecto 16 documentado; não é perfil de dispositivo).
- Scripts `Run-VoiceLoadProfile.ps1` e `Package-CueDeckPortable.ps1`.
- Pesquisa ASRC em `docs/research/praticas-asrc.md`.
- Contadores atómicos de overflow/underflow na FIFO secundária.
- ASRC por ocupação + resample linear (`AsrcLinearResampler`, ≤2 frames/bloco).
- PA: `audioDeviceStopped` marca dispositivo perdido, libera vozes, pára gravação, sem fallback; preflight bloqueia; `playFile` recusa.
- MIDI Learn para GO/Stop/Panic/Pause; bindings em `midiBindings` no JSON; a pressão que ensina não dispara.
- MIDI Clock IN (`MidiClockReceiver`): Start/Continue/Stop/F8/SPP, BPM estimado; **não comanda o áudio**.
- MTC Quarter Frame IN sintético → `TimecodeClock` locked; **não é certificação de hardware**.
- Feedback MIDI do GO (Note On vel 1 + Off) na primeira saída; `MidiLoopGuard` anti-eco; Thru desligado.

**Ainda por fazer:** laço ASRC medido com duas placas; VST fora de processo; LTC/MTC físico; cursor Stems; Clock a comandar transporte musical; 128 vozes medidas; MSI/assinatura; ensaio de carga 4 h. Não certificar hardware.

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

Escolha de porta MIDI OUT; Full Frame MTC SysEx; ou perfil de carga de vozes no PC de referência.

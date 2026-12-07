# SYNC — MIDI e timecode

## Responsabilidade

MIDI IN/OUT, Learn e feedback; MIDI Clock, MSC e MMC conforme o plano; LTC/MTC IN/OUT; trigger-only, chase, perda de sinal e rearme; separação clara entre simulação e integração física real.

## Ficheiros que controla

`src/control/Midi*`, `src/control/Msc*`, `src/control/Mmc*`, `src/control/Mtc*`, `src/control/TimecodeClock.*`, `src/control/PrimaryClockLossPolicy.h`, `src/sync/**`, testes `midi_*`, `msc_*`, `mmc_*`, `mtc_*`, `ltc_*`.

## Estado atual — BLOQUEADO

LTC/MTC estão **suspensos por decisão explícita do utilizador** (2026-11-12). Não é uma falha técnica; é uma decisão de produto. Código e dados anteriores foram preservados. Não retomar sem autorização.

## Estado atual confirmado do que existe

- MIDI Note On → GO/Stop/Panic/Pause, Learn, feedback, MIDI Clock IN/OUT, MSC (GO/STOP/RESUME + Q_number, Q_list vazio ou `1`) e MMC (STOP/PAUSE/PLAY) implementados e testados.
- MSC Q_path / Lighting / All-types e MMC LOCATE/FF/Rewind/Record são reconhecidos e **recusados** de forma explícita.
- `MmcCommandDecoder` PLAY mapeia para `resumeAll`, não para GO. Isto deve manter-se documentado.
- LTC OUT é fixture sintético (`renderLtcAudioFrame`), não bus de timecode em hardware.

## Decisões importantes

- Nunca declarar timecode físico com base em teste sintético.
- Recusar comandos não implementados é comportamento correto, não lacuna a esconder.
- `PrimaryClockLossPolicy` existe como política, sem ensaio de hardware.

## Última alteração

Nenhuma nesta sessão.

## Testes executados

`midi_router`, `midi_clock`, `midi_clock_out`, `midi_loop_guard`, `mtc_quarter_frame`, `msc_decoder`, `mmc_decoder`, `ltc_roundtrip`, `ltc_rates`, `primary_clock_loss`, `timecode_clock`, `timecode_cue`, `midi_send_cue` — aprovados no baseline 39/39. Todos sintéticos.

## Problemas pendentes

- Suspensão de LTC/MTC por decisão do utilizador.
- Sem multi-cue-list MSC, sem MMC shuttle.
- Sem ensaio com consola MSC real nem com hardware de timecode.

## Próximo passo

Nenhum. Aguarda autorização explícita do utilizador para retomar LTC/MTC.

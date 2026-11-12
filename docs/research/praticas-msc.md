# Práticas MIDI Show Control (MSC) — CueDeck

Data: 2026-11-12 (actualizado overnight)

Consulta para comando MSC Sound (GO/STOP/RESUME + Q_number). Base: MMA RP-002 (MSC 1.0) e [midi.org/midi-show-control](https://midi.org/midi-show-control). Este texto não substitui a especificação.

## Estrutura

SysEx Universal Real-Time:

`F0 7F <device_ID> 02 <command_format> <command> [Q_number…] [00 Q_list…] F7`

- Sub-ID `02` = MSC.
- `device_ID` `7F` = all-call.
- `command_format` Sound general = `10` hex.
- Comandos básicos: `01` GO, `02` STOP, `03` RESUME.
- `Q_number` = ASCII até `00`; CueDeck arma a standby cujo `number` coincide exactamente.

## Decisões

### Adoptar

- CueDeck reconhece Sound (`format=10`) + GO/STOP/RESUME.
- GO sem Q_number = standby actual; com Q_number = arma cue pelo campo `number` e dispara.
- Fixture sintético em testes; sem afirmar hardware MSC no ensaio.

### Adaptar

- RESUME → `AudioEngine::resumeAll` (não é PauseAll).
- Device ID qualquer (incl. broadcast).
- Q_list vazio ou `"1"` = lista única do projecto; outros valores = GO recusado com status honesto (sem multi-list).

### Rejeitar

- Lighting (`01`) e All-types (`7F`): reconhecidos e **recusados** com estado honesto (só Sound).
- Multi-cue-list; Q_path (terceiro campo) → GO recusado.
- Inventar respostas closed-loop (MSC 1.0 é open-loop).

## Encaminhamento

Backend: `MscCommandDecoder` → `MscDecoded` + despacho em `AppSession`. Tester: `msc_decoder`. Evaluator: não afirmar suporte MSC completo.

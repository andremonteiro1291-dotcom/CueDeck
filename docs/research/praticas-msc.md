# Práticas MIDI Show Control (MSC) — CueDeck

Data: 2026-11-12

Consulta para comando MSC Sound mínimo (GO/STOP/RESUME). Base: MMA RP-002 (MSC 1.0, espelho público em richmondsounddesign.com) e [midi.org/midi-show-control](https://midi.org/midi-show-control). A versão corrente é 1.1 (obter na MMA); este texto não substitui a especificação.

## Estrutura

SysEx Universal Real-Time:

`F0 7F <device_ID> 02 <command_format> <command> [data…] F7`

- Sub-ID `02` = MSC.
- `device_ID` `7F` = all-call.
- `command_format` Sound general = `10` hex.
- Comandos básicos (todos os formatos): `01` GO, `02` STOP, `03` RESUME.
- Sound acrescenta comandos `10`–`1E` (relógio/listas); **não** confundir `command` `10` (GO/JAM_CLOCK) com o `command_format` `10`.

## Decisões

### Adoptar

- CueDeck reconhece só Sound (`format=10`) + GO/STOP/RESUME sem Q_number (cue seguinte / tudo).
- Fixture sintético em testes; sem afirmar hardware MSC no ensaio.

### Adaptar

- RESUME → `AudioEngine::resumeAll` (não é PauseAll).
- Device ID qualquer (incl. broadcast).

### Rejeitar

- Lighting (`01`) e All-types (`7F`) neste marco.
- Cues numeradas / cue lists / GO/JAM_CLOCK até haver mapa de Q_number no projecto.
- Inventar respostas closed-loop (MSC 1.0 é open-loop).

## Encaminhamento

Backend: `MscCommandDecoder` + despacho em `AppSession`. Tester: `msc_decoder`. Evaluator: não afirmar suporte MSC completo.

# Práticas MIDI Clock IN

Data: 2026-11-12

MIDI Clock transporta tempo musical (24 pulses por semínima), não HH:MM:SS:FF. Start `0xFA`, Continue `0xFB`, Stop `0xFC`, Timing Clock `0xF8`, Song Position Pointer `0xF2`. Referência de mensagens de sistema em tempo real: [MIDI 1.0 Message Summary](https://www.midi.org/specifications-old/item/table-1-summary-of-midi-message).

## Decisões

### Adoptar

- Receptor IN que conta ticks, estima BPM e guarda SPP.
- Mostrar estado com a frase «não comanda o áudio» até o transporte musical estar ligado e medido.

### Rejeitar

- Afirmar que o Clock sincroniza o PA ou o LTC.
- Tratar Clock como MTC ou como word clock.

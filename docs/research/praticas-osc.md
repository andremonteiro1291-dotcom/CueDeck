# Práticas OSC — CueDeck

Data: 2026-11-12

Consulta para OSC de controlo (prompt: Atalhos/MIDI/OSC). Este texto não implementa um servidor OSC.

## Decisões

### Adoptar

- MIDI (Note/CC/Learn/Clock/MSC) permanece o caminho de controlo overnight.
- Qualquer UI OSC deve declarar **não implementado** até existir bind de porto + mapa de endereços + testes.

### Adaptar

- Biblioteca futura: preferir algo já ligado ao JUCE ou um receptor mínimo com lista de endereços (`/cuedeck/go`, `/cuedeck/stop`, …) espelhando `Command`.
- Rede: escuta só em loopback por omissão; porto configurável; sem abertura WAN sem preflight.

### Rejeitar

- Fingir que OSC está activo com um porto “placeholder”.
- Aceitar OSC sem autenticação/rede documentada num ensaio.

## Encaminhamento

Backend: stub de estado `OscStatus = não implementado`. Tester: sem teste de protocolo até haver código. Evaluator: PROGRESS não lista OSC como feito.

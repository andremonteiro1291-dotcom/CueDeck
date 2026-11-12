# Práticas LTC OUT — CueDeck

Data: 2026-11-12

Pesquisa overnight para gerar Linear Timecode como áudio (não inventar certificação de hardware). Base: SMPTE ST 12-1 / 12M, [libltc](https://github.com/x42/libltc), encoders de referência (biphase-mark, 80 bits/frame).

## Estrutura do sinal

- 80 bits por frame de TC; sync word fixa nos bits finais.
- Modulação biphase-mark: transição no início de cada bit; bit `1` tem transição a meio.
- Taxa de bits ≈ `fps × 80` (ex. 25 fps → 2 kHz de células).
- Nível típico de ensaio: perto de −3 dBFS (libltc); evitar clipar na interface.

## Decisões

### Adoptar

- LTC OUT = stream de áudio num bus dedicado (não misturar com PA/click sem routing explícito).
- Relógio de origem = `TimecodeClock` interno (já alimentado por cues Timecode / MTC IN sintético).
- Fixture offline: encoder → WAV → `ltc_roundtrip` (já existe ciclo sintético IN).

### Adaptar

- CueDeck já tem ciclo LTC sintético de leitura. OUT = inverter o pipeline: frame → bits → amostras → bus.
- Drop-frame e Daily Jam: fora desta fase; documentar quando existir 29.97 DF.

### Rejeitar

- Afirmar LTC OUT físico sem ensaio em interface real.
- Gerar LTC no mesmo canal que o show sem isolamento de bus.
- Dependência AGPL/GPL nova só para OUT se o encoder interno do repo já cobrir o ciclo de teste.

## Encaminhamento

Fixture: `renderLtcAudioFrame` em `LtcRoundTrip` (bits → biphase-mark f32). Teste: `ltc_roundtrip`. Próxima fatia: injectar num bus `bus.tc` opcional no `AudioEngine` + Definições «LTC OUT» desligado por omissão. Sem hardware = sem certificação.

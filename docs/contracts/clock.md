# Contrato — Clock

## Tipos

- `SampleTime`: `int64` — posição no domínio do motor (amostras @ sample rate do projecto).
- `TimecodeValue`: HH:MM:SS:FF + `frameRate` (ex. 25) + `dropFrame` bool.
- `ClockSource`: `Internal` | `LTC` | `MTC` | `MIDI_Clock`.

## Estado

```
ClockState {
  source: ClockSource
  sampleTime: SampleTime
  locked: bool
  frameRate: float
  lastError: string | null
}
```

## Regras

- O scheduler agenda em `SampleTime` do motor.
- LTC/MTC convertem para amostra com offset configurável; erro residual documentado, não inventado.
- Perda de lock > tolerância → política M5 (não parar cues manuais por defeito).
- Em M0: fonte `Internal` obrigatória; LTC prova offline encoder↔decoder.

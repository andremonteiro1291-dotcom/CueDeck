# Contrato — Commands

Todos os comandos passam pelo `CommandDispatcher`. A UI **não** chama o motor directamente.

## Comandos M0/M1

| Comando | Payload | Efeito |
|---|---|---|
| `PlayCue` | `cueId`, `generation` | Arranca instância; não altera selecção |
| `Go` | — | Dispara a cue seleccionada **uma vez**; avança selecção segundo regra |
| `PauseAll` | — | Pausa instâncias activas |
| `StopAll` | `fadeMs` | Para com fade (defeito) |
| `Panic` | — | Silêncio imediato; invalida gerações futuras |
| `SelectCue` | `cueId` | Só selecção; **não** reproduz |
| `SetBusGain` | `busId`, `gainDb` | Fader de master |
| `LoadProject` | `path` | Abre projecto; **sem autoplay** |
| `SaveProject` | `path` | Persiste schema v1 |

## Regras

- `SelectCue` ≠ `PlayCue`.
- GO: uma activação por pressão; ignorar auto-repeat de teclado.
- `Panic` tem prioridade sobre a fila; nenhum auto-follow antigo sobrevive (generation IDs).
- Atalhos desactivados enquanto um campo de texto tem foco.

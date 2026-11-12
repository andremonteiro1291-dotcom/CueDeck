# Contrato — Commands

Todos os comandos passam pelo `CommandDispatcher`. A UI **não** chama o motor directamente.

## Comandos M0/M1

| Comando | Payload | Efeito |
|---|---|---|
| `PlayCue` | `cueId`, `generation` | Arranca instância; não altera selecção |
| `Go` | — | Dispara a cue em **standby** uma vez. A selecção do inspector não muda o alvo do GO |
| `PauseAll` | — | Pausa instâncias activas |
| `StopAll` | `fadeMs` | Para com fade (defeito) |
| `Panic` | — | Silêncio imediato; invalida gerações futuras |
| `SelectCue` | `cueId` | Só selecção; **não** reproduz |
| `SetBusGain` | `busId`, `gainDb` | Fader de master |
| `LoadProject` | `path` | Abre projecto; **sem autoplay** |
| `SaveProject` | `path` | Persiste schema v1 |

## Regras

- `SelectCue` ≠ `PlayCue`. A standby é outra posição: o clique na lista só selecciona.
- Sem ficheiro, ou com ficheiro em falta, o GO não toca e a standby não avança.
- Transição Manual avança a standby para a cue seguinte. Auto-continua dispara a seguinte no mesmo instante. Auto-segue só quando a cue acaba sozinha.
- Fonte: `docs/research/praticas-janela-cues.md` (2026-11-12).
- GO: uma activação por pressão; ignorar auto-repeat de teclado.
- `Panic` tem prioridade sobre a fila; nenhum auto-follow antigo sobrevive (generation IDs).
- Atalhos desactivados enquanto um campo de texto tem foco.

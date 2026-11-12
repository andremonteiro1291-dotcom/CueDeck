# Práticas Recall de snapshots — CueDeck

Data: 2026-11-12

O prompt lista Recall de snapshots na versão completa, em fase explícita. Overnight: GO de cues `Snapshot` / `Recall` / `SnapshotRecall` **avança a standby** e regista erro honesto — não altera gains/plugins.

## Decisões

### Adoptar

- Snapshot futuro: estado de masters/buses (+ inserts VST quando existirem) com UUID.
- Recall: aplicar estado sem autoplay de cues.

### Adaptar

- Primeiro só gains de bus; depois plugins com compensação de latência.

### Rejeitar

- Fingir recall que muda UI sem persistência.
- Aplicar snapshot em Espetáculo sem confirmação (política a definir).

## Encaminhamento

Backend: recusa actual em `CommandDispatcher`. Próxima fatia: estrutura `SnapshotDocument` no JSON.

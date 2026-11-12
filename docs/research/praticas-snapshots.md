# Práticas Recall de snapshots — CueDeck

Data: 2026-11-12 (actualizado overnight)

## Estado actual

GO de cues `Snapshot` / `Recall` / `SnapshotRecall` aplica **só gains de bus** do documento JSON (`snapshots[]`). `mediaPath` = id ou nome. Sem plugins/VST nesta fase. Standby avança mesmo se o snapshot faltar (erro em `lastError`).

## Decisões

### Adoptar

- Snapshot com UUID + nome; payload mínimo `busGains[{busId,gainDb}]`.
- Recall: aplica estado sem autoplay de cues.

### Adaptar

- Primeiro só gains de bus; depois plugins com compensação de latência.
- Captura a partir dos buses actuais = próxima fatia (comando CaptureSnapshot).

### Rejeitar

- Fingir recall de plugins inexistentes.
- Prometer paridade QLab/SFX nesta fase.

## Encaminhamento

`ProjectStore` serializa `snapshots`; `CommandDispatcher` → `onSnapshotRecall`; `AppSession` aplica via `AudioEngine::setBusGainDb` e actualiza `Project.buses`.

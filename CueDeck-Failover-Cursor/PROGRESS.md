# Progresso Failover (isolado de docs/PROGRESS.md)

Escrito aqui para não colidir com outros agentes que actualizam `docs/PROGRESS.md`.

## P0 — Base técnica (código escrito, sem build)

**Data:** 2026-12-18  
**Restrição:** só ficheiros novos em `src/failover/` + testes novos; sem CMake, sem UI partilhada, sem MVP TCP.

### Entregue

| Item | Estado |
|---|---|
| `FailoverFrameCodec` (BE + JSON, parcial, multi-frame, máx. 256 KiB) | Escrito |
| `FailoverClock` (injectável, offset/RTT) | Escrito |
| `FailoverAuthority` (manual/semi/auto; `onNetworkLoss` não promove) | Escrito |
| `IFailoverTransport` + `InMemoryFailoverTransport` | Escrito |
| `ProjectRevisionJournal` (esqueleto deltas / consistência unsaved) | Escrito |
| Testes `failover_frame` / `failover_authority` / `failover_transport_memory` | Escritos |
| Ligação CMake / CTest | **Adiada** (ficheiro partilhado) |
| Extrair autoridade da UI (`MainComponent` / Settings) | **Adiada** (código partilhado) |
| GO rejeitado no `CommandDispatcher` | **Adiada** (código partilhado) |

### Próxima acção (quando autorizado a tocar em partilhados ou só P1 novo)

1. Registar fontes e testes no `CMakeLists.txt` (coordenar com outros agentes).
2. P1 em ficheiros novos: discovery / pairing / TLS stubs sob `src/failover/`.
3. Só depois: gancho Authority na UI e depreciação do mirror por botão.

### Builds

Nenhuma. Sem compile nesta tarefa.

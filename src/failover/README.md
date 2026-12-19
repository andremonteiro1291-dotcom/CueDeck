# CueDeck Failover (módulo nativo)

Código novo do Failover, isolado do MVP TCP em `src/remote/RemoteFailover*`.

## P0 (actual)

| Ficheiro | Função |
|---|---|
| `FailoverFrameCodec` | Framing `uint32 BE` + JSON UTF-8 (máx. 256 KiB) |
| `FailoverClock` | Relógio monotónico injectável + offset/RTT |
| `FailoverAuthority` | Autoridade fora da UI (manual/semi/auto; rede não promove) |
| `IFailoverTransport` / `InMemoryFailoverTransport` | Transporte injectável para testes |
| `ProjectRevisionJournal` | Diário de revisões (esqueleto sync P2) |

## Integração adiada (evitar conflitos com outros agentes)

- **Não** alterar `CMakeLists.txt` até consolidação (testes ainda não registados no CTest).
- **Não** ligar a `MainComponent` / `SettingsView` / `CommandDispatcher` nesta fase.
- **Não** modificar `RemoteFailoverTransport` (MVP) até P1.

Testes escritos (ainda por ligar no CMake):

- `tests/unit/failover_frame_test.cpp`
- `tests/unit/failover_authority_test.cpp`
- `tests/unit/failover_transport_memory_test.cpp`

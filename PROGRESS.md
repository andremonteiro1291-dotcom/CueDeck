# PROGRESS — CueDeck

Última actualização: 2026-11-12

## Checkpoint actual

**Marco:** M0 em curso  
**Próxima tarefa exacta:** Scaffold CMake + app JUCE 9.0.5 mínima + smoke CTest.

## Ambiente inventariado

| Item | Valor | Estado |
|---|---|---|
| OS | Windows 10.0.19045 x64 | OK |
| CMake | 4.3.2 (`C:\Program Files\CMake\bin\cmake.exe`) | OK |
| MSVC | VS Build Tools 2026 18.5.0 — `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools` | OK (carregar Dev shell) |
| Windows SDK | 10.0.26100.0 | OK |
| Git | 2.55.0 | OK |
| GitHub | `andremonteiro1291-dotcom/CueDeck` (privado) | OK |
| JUCE pin | 9.0.5 / `d60b7a78030661574a615b586d9325ba7a7fa7dd` | A integrar |
| ASIO SDK | — | **Ausente** |
| VST3 SDK local | — | **Ausente** (a obter via pin) |
| Hardware áudio ref. | Desconhecido | Testes ASIO físicos **pendentes** |
| MCP REA (`user-rea`) | Disponível no Cursor | Usar só em tarefas delimitadas |
| Qt | Não instalado / não usar | ADR 0001 |

## Sessão — log

### 2026-11-12 — Bootstrap + docs M0

**Feito:**
- Repo privado criado e push: https://github.com/andremonteiro1291-dotcom/CueDeck
- Estrutura `src/`, `tests/`, `docs/`, mockups em `docs/mockups/`
- Docs: architecture, research, licenses, ADR 0001, contratos, rastreabilidade
- Inventário de ferramentas registado neste ficheiro

**Comandos:**
- `gh repo create CueDeck --private --source=. --remote=origin --push`
- `vswhere` → Build Tools 2026; `cmake --version` → 4.3.2

**Testes:** nenhum binário ainda (pré-scaffold).

**Pendências:** build JUCE; WAV; save/reopen; LTC; VST3 window; multi-device.

## Estados de prova (legenda)

- **implementado** — código presente
- **compilado** — build OK
- **testado automaticamente** — CTest/teste offline passou
- **testado em hardware** — dispositivo físico
- **pendente** — não feito / bloqueado

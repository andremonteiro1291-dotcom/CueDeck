# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** (a actualizar após commit) — Snapshot recall (só gains de bus) + teste `snapshot_recall`.

Build Release + CTest (31) OK. Sem certificação de hardware. Coordenador a solo.

### Entregue nesta continuação overnight

- Persistência `snapshots[]` (id, nome, busGains)
- GO Snapshot/Recall aplica gains via `AudioEngine::setBusGainDb`
- Cue demo `09 Recall quieto` → `snap.demo.quiet`
- Testes `project_roundtrip` + `snapshot_recall`
- Docs: manual + `praticas-snapshots.md` alinhados com o estado real

### Ainda por fazer (precisa hardware ou fase maior)

Captura de snapshot · ASRC duas placas · VST OOP · LTC/MTC físico · Stems cursor · 128 vozes + 4 h · MSI VM + assinatura · MSC Q_number · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** `22c2e0f` — MidiSend NoteOff + Snapshot/OscSend refuse + Timecode/MidiSend.

Build Release + **30/30** CTest OK. Sem certificação de hardware. Coordenador a solo.

### Entregue nesta continuação overnight

Ver commits desde `70b8c3c`: persistência M7, sync/controlo, empacotamento honesto, cues MidiSend/Timecode, stubs honestos OSC/Snapshot.

### Ainda por fazer (precisa hardware ou fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico · Stems cursor · 128 vozes + 4 h · MSI VM + assinatura · MSC Q_number · OSC real · Snapshots reais

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

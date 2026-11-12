# PROGRESS — CueDeck

Última actualização: 2026-11-12 (sessão overnight, sem intervenção)

## Checkpoint

**HEAD:** ver `git log -1` (main privado). Build Release + **31/31** CTest OK. Pacote portátil regenerado. Sem certificação de hardware. Coordenador a solo (agente principal Composer).

### Entregue nesta continuação overnight

| Fatia | Notas |
| --- | --- |
| Snapshot recall/captura | Só gains de bus; Definições → Capturar |
| MSC Sound + Q_number | Arma `cue.number` exacto |
| Fade de bus | `fadeBusGainDb` rampa linear |
| LTC OUT fixture | `renderLtcAudioFrame` (sem bus TC no motor) |
| Espetáculo | Bloqueia delete/rename/grupos/região/duração/saída/timeline/snapshots/dispositivos |
| Ensaio | Selecção arma standby |
| Atalhos lista | Delete, Ctrl+D/N/W/M, Alt+↑/↓ |
| Demo | Cues 09–12 Snapshot/Fade/MidiSend/Timecode |
| Preflight | `snapshot.missing` |

### Ainda por fazer (hardware / fase maior)

ASRC duas placas · VST OOP · LTC/MTC físico + bus TC · Stems cursor · 128 vozes + 4 h · MSI (WiX ausente no PATH) · MSC Q_list · OSC real · plugins em snapshot

## Build

```powershell
cmake --build --preset windows-msvc-release --config Release -- /m:1
ctest --preset windows-msvc-release --output-on-failure
.\scripts\Package-CueDeckPortable.ps1
```

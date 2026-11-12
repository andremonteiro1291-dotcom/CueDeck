# Contrato — Graph IDs e buses

## Identificadores

| Tipo | Formato | Notas |
|---|---|---|
| `BusId` | string estável (ex. `bus.pa`) | Editável o nome; ID estável |
| `DeviceEndpointId` | string (ex. `dev.wasapi.default`) | Um endpoint = um device stream |
| `VoiceId` | UUID de instância de reprodução | Diferente da definição de cue |
| `CueId` | UUID | Definição persistida |
| `GenerationId` | uint64 monotónico | Cancela eventos futuros |

## Cadeia (M0 simplificada)

```
fonte/clip → ganho/envelope → Bus lógico → fader/mute → medição → matriz → DeviceEndpoint
```

## Regras

- Preview **nunca** é enviado automaticamente ao PA.
- Click/guia nunca caem no PA por fallback.
- Missing device: erro explícito; **sem** fallback silencioso para outro device.
- Dois buses no mesmo canal físico: soma explícita; um escritor por buffer físico no device.
- Feedback/ciclos na matriz lógica: bloqueados na validação.

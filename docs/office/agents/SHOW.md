# SHOW — Cues e operação de espetáculo

## Responsabilidade

GO, standby, grupos, playlists e AutoFollow; stems sincronizados; Stop, Pause, Resume, PANIC e rearme explícito; modos Preparação, Ensaio e Espetáculo.

## Ficheiros que controla

`src/cues/**`, `src/control/CommandDispatcher.*`, `tests/unit/scheduler_*`.

## Estado atual confirmado

Verificado por leitura de código:

- `CommandDispatcher::dispatch` cobre `Go`, `PauseAll`, `StopAll`, e as cues de transporte `TransportCue::Stop/Pause/Resume/Fade`.
- Cue `Stop` chama `engine->stopAllWithFade`; cue `Pause` chama `pauseAll`; cue `Resume` chama `resumeAll`. Ou seja: ao nível da cue, a semântica é global, não por cue alvo.
- Existe stop por cue na UI (`CuesView::onStopCue` → `dispatcher().stopCue(id)` → `engine->stopCue(id)`). As duas coisas coexistem e não significam o mesmo.
- `PANIC` exige rearme: `AppSession` devolve "Motor em PANIC; rearme necessário." e `MainComponent` só mostra o botão Rearmar (`R`) com PANIC ativo.
- Stems é recusado honestamente: "Stems ainda não têm cursor único no motor. O GO não toca."
- `src/control/CommandDispatcher.cpp` tem ~1059 linhas — dentro do limite, mas é o ficheiro a vigiar.

## Decisões importantes

- GO dispara a cue em standby, não a selecionada. Seleção, standby e reprodução são coisas distintas.
- PANIC cancela auto-follows futuros e obriga a rearme explícito.
- Recusar é preferível a fingir: Stems não toca enquanto não houver cursor único.

## Última alteração

Nenhuma nesta sessão. Último trabalho em `src/cues/` e `src/control/` é anterior a `e2036dc`.

## Testes executados

`scheduler_go`, `scheduler_standby`, `scheduler_group`, `scheduler_wait`, `scheduler_playlist` — aprovados no baseline 39/39.

## Problemas pendentes

- `docs/limitacoes.md` diz que Stop/Pause/Resume das cues são "All" e que não há stop por cue alvo. O código tem ambos. A documentação precisa de ser corrigida para descrever a distinção em vez de negar a existência.
- Sem ensaio de operação real em modo Espetáculo.
- Stems continua sem cursor único.

## Próximo passo

Aguarda o coordenador. Não abrir trabalho em paralelo com AUDIO-01.

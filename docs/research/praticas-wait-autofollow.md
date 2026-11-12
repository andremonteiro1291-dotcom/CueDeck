# Práticas da Wait e do Auto-segue

Data: 2026-11-12

Consulta para o tempo de uma cue Wait e para o sítio onde esse tempo é contado. Este texto não altera código. Não reabre o inspector de áudio de `docs/research/praticas-janela-cues.md` nem o tipo Wait de `docs/research/praticas-tipos-de-cue.md`.

No QLab, a Wait só decorre. O post-wait fica automaticamente igual à duração, e a cue serve numa sequência com auto-follow ou auto-continue. Página: [Wait Cues](https://qlab.app/docs/v5/other-cues/wait-cues/). Auto-continue arranca a seguinte depois do post-wait, que por omissão é zero e portanto no mesmo instante. Auto-follow arranca a seguinte quando a acção acaba. Manual não arranca outra cue. Páginas: [Cue Sequences](https://qlab.app/docs/v5/fundamentals/cue-sequences/), [The Inspector](https://qlab.app/docs/v5/fundamentals/inspector/).

O `juce::Timer` corre na message thread. O intervalo não é garantido melhor do que cerca de 10–20 ms, e alonga-se se a message thread estiver ocupada. `startTimer` pode ser chamado de qualquer thread; o callback é que corre sempre na message thread. Página: [juce::Timer](https://docs.juce.com/develop/classjuce_1_1Timer.html). O prompt do CueDeck diz que o contador de amostras do áudio é o relógio de agendamento e que os timers da UI não são o relógio musical.

## Como `durationSec` se lê

Em `CueDefinition`, `durationSec` é um número em segundos. O significado depende do tipo.

| Tipo | `durationSec` |
|---|---|
| Wait | A duração da acção. É o único tempo que conta. `startSec`, `endSec` e `mediaPath` não entram. |
| Audio | Duração do ficheiro para mostrar. A região que toca continua a ser `startSec`/`endSec`, como na página da janela de cues. Não é uma espera. |
| Marker/Note | Zero. A acção acaba no próprio GO. |

Zero numa Wait é uma espera nula: a acção acaba no bloco em que o GO a arranca, no offset zero. Um valor negativo é cue partida: não corre e a standby não avança.

A amostra de fim é `amostraDeArranque + duraçãoEmAmostras`, com a duração arredondada a partir de `durationSec` vezes a sample rate do motor. Não se usa o relógio da parede.

## As três transições

- **Manual.** O GO arranca a contagem e passa a standby à cue seguinte. Quando o tempo acaba, não arranca ninguém.
- **Auto-continua.** A cue seguinte arranca no mesmo instante em que a Wait arranca. `durationSec` não a atrasa. O CueDeck não copia o post-wait automático do QLab, que faria a seguinte esperar pela duração.
- **Auto-segue.** A cue seguinte arranca quando a contagem chega à amostra de fim. É esta a espera entre duas cues. Stop e Panic não são esse fim: cancelam a espera e a seguinte não chega a começar.

Uma cadeia segue a regra já escrita: o GO deixa a standby na primeira cue que a cadeia não arrancou.

## Onde corre o relógio

A message thread mostra o tempo que falta e aplica o comando de arrancar a cue seguinte. Não é ela que decide o instante. `juce::Timer` serve, no máximo, para refrescar esse número no ecrã. Se for ele a disparar o Auto-segue, a espera atrasa sempre que a UI estiver ocupada.

A audio thread só acumula amostras da Wait. Quando o bloco atravessa a amostra de fim, marca o prazo cumprido e o offset dentro do bloco. Não aloca, não fecha locks que não sejam de tempo real, não abre ficheiros, não mexe na UI e não constrói a cue seguinte. Quem arranca a seguinte é a message thread, alinhada a esse offset, para o som não esperar pelo próximo ciclo da UI.

### Decisão: adaptar

A Wait sem áudio e as três transições adoptam-se, com `durationSec` como duração da acção. Rejeitar o post-wait automático do QLab. Rejeitar `juce::Timer` como relógio do Auto-segue.

## Encaminhamento

Backend: numa Wait, `durationSec` é a duração; zero acaba no offset zero do bloco; negativo não corre e não avança a standby. Manual só conta. Auto-continua arranca a seguinte já. Auto-segue só na amostra de fim. A audio thread conta amostras e publica o offset; a message thread arranca a seguinte. Stop e Panic cancelam a espera. `juce::Timer` não dispara o seguimento.
Tester: Wait de 2 s em Auto-segue só deixa sair a seguinte ao fim desses 2 s de amostras, com a message thread ocupada na mesma. Auto-continua não espera os 2 s. Manual não arranca a seguinte quando o tempo acaba. Wait 0 em Auto-segue arranca a seguinte no mesmo GO. Wait negativa não avança. Panic a meio não deixa a seguinte começar.

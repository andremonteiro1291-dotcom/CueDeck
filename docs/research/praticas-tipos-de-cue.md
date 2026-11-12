# Práticas dos tipos de cue

Data: 2026-11-12

Consulta para os tipos pedidos no prompt do CueDeck: Audio, Group (paralelo, sequencial, stems), Wait, Fade, Stop, Pause, Resume, Playlist e Marker/Note. Este texto não altera código. Não copia a interface do QLab. MIDI Send, OSC Send, Timecode e Recall de snapshots ficam para as fases que o prompt já separou; não se desenham aqui.

O GO dispara a cue em standby, uma vez, e não usa a selecção do inspector como alvo. Isso já está em `docs/contracts/commands.md` e em `docs/research/praticas-janela-cues.md`. Nesta página, «avançar a standby» quer dizer o mesmo que o playhead do QLab a passar à cue seguinte: o próximo GO não volta a disparar a cue que acabou de correr, salvo quando a regra de baixo diz que a standby fica lá.

Uma cue sem alvo obrigatório, ou com ficheiro em falta, não produz efeito e a standby não avança. É a mesma regra da cue de áudio partida.

Referência pública: [Cues](https://qlab.app/docs/v5/fundamentals/cues/), [Cue Sequences](https://qlab.app/docs/v5/fundamentals/cue-sequences/), [Group Cues](https://qlab.app/docs/v5/fundamentals/group-cues/), [Wait](https://qlab.app/docs/v5/other-cues/wait-cues/), [Memo](https://qlab.app/docs/v5/other-cues/memo-cues/), [Transport](https://qlab.app/docs/v5/other-cues/transport-cues/), [Fading Audio](https://qlab.app/docs/v5/audio/fading-audio/).

## Audio

No QLab, a Audio cue toca o ficheiro alvo. A acção dura o ficheiro, ou menos se a cue estiver cortada, ou mais se repetir. Por omissão, uma cue que já corre ignora outra ordem de arranque. O GO não pára as outras cues.

### No GO

Toca o único ficheiro, do início ao fim da região, com fade-in, fade-out, loop e transição já fixados em `docs/research/praticas-janela-cues.md`. Não muda a selecção. Não pára outras cues. A standby avança segundo a transição: Manual deixa-a na cue seguinte; Auto-continua e Auto-segue seguem essa página.

Repetições: 1 é uma passagem; um inteiro maior é esse número de passagens da região; infinito repete até Stop ou Panic. O interruptor de loop já existente mapeia uma passagem ou infinito. Sair do loop no fim da região actual é outro comando, não um segundo GO.

Se a mesma cue de áudio já está a tocar, a segunda ordem ignora. Reiniciar, alternar arranque/paragem, ou sobrepor outra instância só acontecem se a cue o tiver marcado. Sobrepor tem um tecto de vozes; ao chegar ao tecto a instância nova não entra e a cue mostra o erro.

### Não faz

Não toca ao seleccionar. Não toca sem ficheiro, e nesse caso a standby fica. Não manda preview nem click para o PA. Não usa slices, curva integrada, rate nem pitch.

### Decisão: adaptar

O tipo adopta-se. A superfície do inspector de áudio não se reabre. As repetições contadas, o sair do loop e o retrigger são dados desta cue, não modos novos do QLab.

## Group

O QLab tem cinco modos no mesmo contentor. Timeline arranca todos os filhos ao mesmo tempo e, num GO, o playhead passa para depois do grupo. Start First arranca o primeiro filho e o playhead também salta para fora; os outros filhos só correm se estiverem ligados por auto-continue ou auto-follow. Start First And Enter mete o playhead no filho seguinte e o manual diz que isso equivale a não haver grupo. Playlist, dentro do grupo, arranca o primeiro filho, passa o playhead para depois do grupo e segue os filhos um a um, com crossfade, loop e shuffle opcionais. Start Random não entra nesta lista. A página dos grupos não descreve stems com um cursor único.

O prompt pede três modos, e uma regra: se faltar um membro, o grupo crítico não arranca e mostra a causa. Não arranca pela metade sem uma opção declarada.

### Paralelo

No GO, todos os membros prontos arrancam no mesmo índice de amostra do motor. A standby passa para a primeira cue depois do grupo. A transição do grupo em si é que liga o que vem a seguir: Auto-continua no instante do GO; Auto-segue quando o último membro acaba. Os filhos não se disparam uns aos outros por auto-continua ou auto-segue.

Não faz: não espera um GO por filho; não arranca se um membro obrigatório estiver partido; não promete o mesmo índice de amostra entre interfaces com relógios independentes.

Decisão: **adaptar**. É o Timeline do QLab, sem pré-espera nos filhos e sem a moldura verde.

### Sequencial

No GO, arranca o primeiro filho e a cadeia que a transição desse filho já define. A standby fica no primeiro filho que essa cadeia não arrancou, ainda dentro do grupo, ou na primeira cue depois do grupo se a cadeia o esgotar. O GO seguinte, com a standby nesse filho, trata-o como qualquer outra cue.

Não faz: não salta por cima de um filho Manual; não baralha a ordem; não arranca o grupo se um membro obrigatório estiver partido.

Decisão: **adaptar**. Não é o Start First, que saltaria esses filhos, nem o Start First And Enter, que o manual trata como organização.

### Stems

No GO, todos os stems arrancam no mesmo índice de amostra e no mesmo cursor. Pause, seek, loop e resume aplicam-se a todos no mesmo passo. Click e guia desse grupo só saem pelo routing de click, nunca por fallback para o PA.

Não faz: não arranca com um stem em falta; não deixa um stem seguir sozinho; não garante alinhamento à amostra entre relógios de interfaces independentes.

Decisão: **adoptar**. Não há modo equivalente na página de grupos do QLab 5. O comportamento é o do prompt.

## Wait

No QLab, a Wait só decorre. Serve numa sequência, ou como temporizador. Não tem alvo.

### No GO

Começa a contar a duração da cue. Não emite áudio nem mexe em níveis. Auto-continua arranca a cue seguinte no mesmo instante, como nas outras cues. Auto-segue arranca a seguinte quando a duração chega ao fim. É assim que se faz uma espera entre duas cues, sem um campo de pós-espera no inspector de áudio. Manual deixa a standby na cue seguinte enquanto o tempo corre.

### Não faz

Não pausa áudio. Não substitui um fade. Não fica partida por não ter ficheiro.

### Decisão: adoptar

## Fade

No QLab, fade é uma mudança de valor ao longo do tempo. Precisa de alvo e de duração, e de alterar pelo menos um parâmetro, senão não está funcional. Pode ter como alvo uma cue ou um patch de saída. Há a opção de parar o alvo quando o fade acaba. O Reset trata a alteração feita por um Fade como temporária.

### No GO

Ao longo da duração, leva o nível ao vivo do alvo — uma instância identificada ou um bus identificado — do valor actual até ao valor desta cue. A curva por omissão é linear. Equal-power é uma escolha explícita da cue. Se a cue disser para parar o alvo no fim, a instância pára quando o fade acaba; sem isso, o alvo continua no nível novo. A standby avança para depois da cue Fade.

Um fade novo no mesmo parâmetro substitui a rampa anterior. Se o operador mexer nesse fader durante a rampa, a rampa suspende-se e o ecrã mostra a automação suspensa.

### Não faz

Não grava o ganho na definição da cue. Não arranca uma cue parada. Não pára as outras cues, salvo o alvo e só se «parar no fim» estiver ligado. Sem alvo, ou sem parâmetro, não corre e a standby fica.

### Decisão: adaptar

Adoptam-se o alvo explícito, a duração e o efeito temporário. Rejeitam-se os cinco desenhos de curva, o domínio do slider e os fades de geometria ou de luz.

## Stop

No QLab, Stop manda o alvo parar. As cues de transporte não levam o playhead para o alvo nem para a cue a seguir ao alvo; o GO que as dispara é que segue a lista. Sem alvo, a cue de transporte fica partida.

### No GO

Pára a instância nomeada. Por omissão fá-lo com o fade desta cue. Paragem imediata é um campo desta cue, não o Panic. Cancela o auto-segue ainda não cumprido desse alvo. A standby avança para a cue a seguir a este Stop, não para o alvo.

### Não faz

Não é Stop All nem Panic. Não pára cues que não sejam o alvo. Sem alvo, não corre e a standby fica.

### Decisão: adaptar

O alvo e o «não saltar a standby para o alvo» adoptam-se. O fade por omissão é o do prompt; o QLab não descreve esse fade dentro da cue Stop.

## Pause

No QLab, Pause manda o alvo pausar. Exige alvo.

### No GO

Mantém a posição da instância nomeada. Num grupo de stems, pausa todos os stems no mesmo passo. A standby avança para depois desta cue. Se o alvo existe mas não está a tocar, a cue completa sem mudar áudio e a standby avança na mesma.

### Não faz

Não é Pause All. Não recua para o início. Não liberta a instância. Sem alvo, não corre e a standby fica.

### Decisão: adoptar

## Resume

O QLab não tem uma cue Resume. A Start diz ao alvo para começar ou, se estiver em pausa, para continuar. Isso mistura dois actos.

### No GO

Continua, do ponto em que ficou, a instância que está em pausa. Num grupo de stems, continua todos do cursor comum. A standby avança para depois desta cue.

### Não faz

Não cria instância. Não recomeça do início. Se o alvo está parado ou nunca arrancou, não toca e a standby fica. Sem alvo, a standby fica.

### Decisão: adaptar

O continuar depois da pausa adopta-se. Rejeita-se a Start do QLab como tipo único.

## Playlist

No QLab isto é um modo de Group: um GO arranca o primeiro filho, o playhead passa para depois do grupo, e os filhos seguem um a um. Crossfade, loop e shuffle são opcionais.

### No GO

Arranca o primeiro item de áudio da lista. Quando esse item acaba, arranca o seguinte, sem outro GO. A standby passa para a primeira cue depois da Playlist. Crossfade só se a Playlist tiver um tempo de fade maior que zero; a omissão é zero. Loop e shuffle só se a cue os tiver ligados; a omissão é desligados.

### Não faz

Não é a grelha de pads. Não salta de item quando chega outro GO. Não arranca se um item estiver em falta, e a standby fica. Não manda o áudio para o PA por ser uma lista: cada item usa o routing da Playlist, e click continua fora do PA.

### Decisão: adaptar

É um tipo próprio, não um quinto modo de Group. A passagem automática de item em item adopta-se. O segundo GO a saltar de faixa rejeita-se.

## Marker/Note

No QLab, a Memo não tem efeito quando arranca. Serve para uma nota ao operador ou para separar a lista. Não deve ficar partida.

### No GO

Não emite áudio, não altera níveis e não tem ficheiro nem alvo. A nota fica visível na linha. A duração é zero. A standby avança. Com Auto-segue ou Auto-continua, a cue seguinte arranca neste mesmo GO, porque a nota não tem duração. Com Manual, só a standby muda.

### Não faz

Não se salta sozinha. Não conta como cue partida por não ter média. Não dispara som.

### Decisão: adaptar

O efeito nulo adopta-se, com o nome Marker/Note. Não se copiam separadores nem ícones.

## Encaminhamento

Frontend: uma lista com o tipo visível e os filhos de Group e de Playlist. Paralelo, sequencial e stems são o modo do Group, não três tipos. Fade, Stop, Pause e Resume mostram o alvo; sem alvo, a linha fica partida. Marker/Note mostra o texto e não pede ficheiro. Playlist mostra loop, shuffle e fade entre itens, todos desligados ou a zero até o operador os ligar.
Backend: GO na standby. Audio conforme `praticas-janela-cues.md`, com repetição contada, ignorar se já toca, e sem som nem avanço se o ficheiro falta. Paralelo: mesmo índice de amostra, standby depois do grupo, filhos sem se encadearem. Sequencial: cadeia pelas transições, standby no Manual seguinte ou depois do grupo. Stems: transporte único; membro em falta bloqueia. Wait só conta. Fade muda nível ao vivo e não a definição. Stop com fade por omissão. Pause guarda a posição. Resume só continua uma pausa. Playlist passa de item sozinha e não arranca incompleta. Note dura zero. Cancelar invalida o auto-segue pendente.
Tester: cada tipo na standby, um GO. Provar que Audio partido, grupo com membro em falta, Fade sem alvo e Resume de cue parada não avançam a standby. Paralelo arranca junto e não pede outro GO. Sequencial com Manual no segundo filho espera esse GO. Stems pausam e continuam juntos, e o click não sai no PA. Playlist não salta com um segundo GO. Note não emite som. Fade não altera o ganho gravado; mexer no fader suspende a rampa.
Evaluator: confirmar que não há cinco modos visuais do QLab, nem Start a fazer de Resume, nem shuffle ou segundo GO na Playlist, e que preview e click continuam fora do PA como em `praticas-preview-pa.md`.

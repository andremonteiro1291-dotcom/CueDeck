# Práticas de preview, click e PA

Data: 2026-11-12

Consulta para o isolamento entre pré-escuta, click/guia e o bus de PA do CueDeck. Este texto não altera código da aplicação. Não copia interface nem código de terceiros.

As decisões são **adoptar**, **adaptar** ou **rejeitar**. O contrato em `docs/contracts/graph.md` já diz que o preview nunca é enviado automaticamente ao PA, que click e guia nunca caem no PA por fallback, e que um dispositivo em falta é erro explícito, sem fallback silencioso. O prompt do produto pede solo seguro (PFL/AFL) por omissão e solo-in-place no PA só como modo explícito. Esta página fixa o comportamento.

## 1. Preview e PFL nunca entram no bus de PA

### O que está documentado

No QLab 5, audition é tocar a cue fora do contexto do espectáculo. O exemplo da documentação é ouvir uma Audio cue nos auscultadores em vez do sistema de som da sala. Em Workspace Settings → Audition, cada tipo de saída escolhe uma de várias políticas. Para áudio, as políticas relevantes são: «Leave output unchanged» (a cue em audition usa a mesma saída que usaria num play normal), «No output», ou «Alternate patch» (usa temporariamente outro patch). O comando chamado Preview, nesse manual, arranca a cue seleccionada pelas saídas **normais**, sem mover o playhead. Audition e audition preview é que usam a saída de audition. Uma cue arrancada de forma normal, enquanto outra está em audition, segue as saídas normais. «Always audition» transforma o GO em audition e marca o modo: o botão passa a azul e a palavra Audition aparece no rodapé.

Página: [Auditioning Cues](https://qlab.app/docs/v5/tools/auditioning-cues/).

A Yamaha descreve o PFL (pre-fader listen) como escuta no jack de auscultadores e, quando existe, na saída monitor ou cue. O PFL não isola o canal na mistura principal esquerda/direita. O som do PA durante o espectáculo não muda por se carregar num PFL. Há um aviso luminoso para o operador saber que o que ouve nos auscultadores não é o que a sala ouve. O AFL é a escuta depois do fader, em geral em buses de saída. O solo-in-place é outra coisa: ao contrário do PFL, afecta a mistura principal.

Página: [Using Solo During Live Mixing](https://hub.yamaha.com/proaudio/livesound/using-solo/) (Steve La Cerra, Yamaha, 2020-01-17).

O Ardour, com «Solo controls are Listen controls» ligado, trata o solo como escuta. Listen corta a alimentação do monitor a partir do master e o monitor passa a receber só o que está em escuta. Listen não faz mute, e o master não é afectado. O ponto de escuta é AFL ou PFL. Solo-in-place, no mesmo manual, é ouvir as pistas em solo no master bus.

Página: [Muting and Soloing](https://manual.ardour.org/mixing/muting-and-soloing/).

O Fender Studio Pro separa um Listen Bus da saída Main. Com «Solo through Listen Bus» ligado, os canais em solo vão para o Listen Bus e os outros continuam no Main. Com essa opção desligada, o solo ouve-se no Main e os outros canais são silenciados. O manual diz que o Listen Bus é independente dos modos Solo Safe e Solo-in-Place.

Página: [The Listen Bus](https://fenderstudiopromanual.fender.com/en/Content/Mixing_Topics/Listen_Bus.htm).

O MultiPlay diz que a função de preview pode ser encaminhada para outra placa estéreo. Não diz que esse preview está proibido de cair na saída de sala. Página: [MultiPlay](https://www.da-share.com/software/multiplay/). Continua só referência de uso, sem código.

No CueDeck, o projecto de demonstração tem um bus `bus.preview` com destino «Auscultadores», mas o registo de routing aponta-o ao mesmo `dev.wasapi.default` que o PA. No motor, uma voz com esse bus não é somada ao buffer único de saída. Também não é escrita num endpoint próprio: deixa de entrar na mistura. Não existe um caminho de PFL separado do solo de bus.

### Decisão: adaptar

O preview do CueDeck é um bus de escuta, no sentido do PFL da Yamaha e do listen do Ardour, não no sentido do botão Preview do QLab.

- Pré-escuta de uma cue, PFL e AFL escrevem só em `bus.preview`, e daí só para o endpoint desse bus.
- Essa escuta não é somada a `bus.pa`, não lhe muda o ganho e não silencia o que já está no PA. O GO continua a usar os buses de espectáculo da cue.
- PFL é o ponto por omissão: antes do fader de programa, para se poder ouvir uma cue com o fader do PA em baixo. AFL é o mesmo bus de preview, depois desse fader. Nenhum dos dois é solo-in-place.
- Se o endpoint de preview faltar, a pré-escuta fica em silêncio e o ecrã mostra o erro. Não há segundo destino no PA.

Rejeitar, para esta escuta, «Leave output unchanged» e o Preview do QLab que usa as saídas normais. Rejeitar «Always audition» como forma de redefinir o GO. Rejeitar a frase do MultiPlay como licença para escolher «outra placa qualquer», incluindo a do PA.

## 2. Click e guia nunca caem no PA por fallback

### O que está documentado

O guia da LibreTracks põe click e guia falada num caminho só de monitor. Na verificação, a saída de click não deve conter música, e as saídas de frente de sala não devem conter click nem deixas faladas.

Página: [Multitrack audio routing for live shows](https://libretracks.com/guides/multitrack-audio-routing/).

O guia da IEM Rig pede, no mínimo, esquerda e direita de FOH, click, e um caminho de cue/talkback. O click vai para os in-ears e não chega à frente de sala. O mesmo texto desaconselha misturar música de FOH e click no mesmo par estéreo à espera de que alguém mute o click.

Página: [Building a Click + Tracks Playback Rig](https://www.iemrig.com/guides/building-a-playback-rig).

Um modelo de rider de teatro pede que click, guia, slate de ensaio e talkback privado fiquem fora das saídas públicas de programa.

Página: [Theatre Sound Tech Rider](https://techrider.live/learn/tutorials/theatre-sound-tech-rider).

No CueDeck, a cue de demonstração «Click guia» aponta a `bus.click`. O routing de demonstração desse bus usa o mesmo `dev.wasapi.default` que o PA, no canal 0. O motor soma no buffer de saída as vozes que não são preview, com o ganho do bus. Com esse projecto, o click pode sair pelos mesmos canais que o PA. Isso é fallback de facto, mesmo com a frase já escrita no contrato do grafo.

### Decisão: adoptar

Click e guia são conteúdo de monitor. No CueDeck partilham o bus `bus.click`; não se abre um segundo bus só para a guia neste passo.

- As amostras de `bus.click` só podem sair pelo endpoint próprio desse bus.
- Se esse endpoint faltar, ou se os canais físicos coincidirem com os canais actuais do PA, o click não é copiado para `bus.pa` nem para esses canais. Fica em silêncio e o preflight marca erro.
- O mesmo vale para um fallback para palco ou broadcast: não são substitutos automáticos.
- Uma cue pode ser mandada ao PA pelo operador, no envio dela. Isso é programação do espectáculo, não fallback. Click e guia não recebem essa atribuição por omissão, nem quando o dispositivo de click falha.

Rejeitar o projecto de demonstração como modelo de routing: PA, click e preview não partilham o endpoint por omissão. Rejeitar «mute no mixer» como única barreira. A barreira é a rota, como pedem a LibreTracks e a IEM Rig.

## 3. Solo-in-place no PA é um modo explícito

### O que está documentado

A Yamaha trata o PFL como não destrutivo para o PA e avisa que o solo-in-place, típico de mesas de estúdio, altera a esquerda/direita principal. O Ardour define solo-in-place como ouvir o solo no master, com as outras pistas cortadas ou atenuadas por um mute cut. O indicador de solo no toolbar pisca enquanto houver solo. No Fender, ouvir o solo no Main e calar o resto é o estado em que «Solo through Listen Bus» está desligado, e esse estado é independente do Listen Bus.

No CueDeck, `setBusSolo` é um booleano por bus. Não há modo PFL, AFL nem solo-in-place no código. Com qualquer bus em solo, `busAudible` torna inaudíveis os buses que não estão em solo, e esse ganho é o que segue para o buffer de saída. O botão «S» do mixer liga este comportamento. É solo-in-place sobre todos os buses, ligado pelo próprio botão, sem um modo à parte e sem aviso de que o PA vai mudar.

### Decisão: adaptar

- Por omissão, o botão de escuta é PFL: cópia para `bus.preview`. O PA, o palco, o broadcast e o click não mudam.
- AFL é só a escolha do ponto de escuta nesse mesmo bus de preview. Não liga solo-in-place.
- Solo-in-place é um modo do workspace, desligado por omissão. Só um comando próprio o liga, e o ecrã mantém um aviso visível enquanto estiver ligado. Não basta a cor do «S».
- Com o modo ligado, o solo corta as outras fontes que alimentam `bus.pa`. Não puxa preview nem click para o PA. Não cala `bus.click`, `bus.preview`, `bus.palco` nem `bus.broadcast` só porque o PA está em solo.
- Desligar o modo repõe a escuta PFL. Não recomeça cues.

Rejeitar o solo actual como omissão. Rejeitar solo-in-front, solo exclusivo e mute cut parcial: fora deste passo. O corte no PA, quando o modo está ligado, é silêncio das outras fontes do PA.

## Encaminhamento

Frontend: a escuta é PFL para o bus Preview e não muda o PA; AFL é o mesmo destino, depois do fader. «Solo no PA» é um comando à parte, visível enquanto ligado. Click e Preview mostram o endpoint próprio; se faltar ou coincidir com o PA, mostram erro e não um destino de sala.
Backend: preview, PFL e AFL só escrevem no endpoint de `bus.preview`. Click e guia só escrevem no endpoint de `bus.click`. Endpoint em falta ou canais partilhados com o PA não produzem soma no PA: silêncio e erro, sem fallback para palco ou broadcast. Solo-in-place nasce desligado e, ligado, só corta as outras fontes do PA.
Tester: com o PA a tocar, PFL, AFL e preview não alteram o que sai no PA; click sem endpoint próprio, ou no mesmo canal do PA, não aparece no PA; o solo por omissão não cala o PA; com «Solo no PA» ligado, o resto do PA cala e click e preview continuam fora dele.
Evaluator: confirmar que o Preview do QLab (saídas normais) e «Leave output unchanged» não foram adoptados, que o «S» por omissão não é solo-in-place, e que o projecto de demonstração já não usa o dispositivo do PA como destino de click nem de preview.

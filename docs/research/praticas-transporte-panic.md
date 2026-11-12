# Práticas de transporte, Panic e buses

Data: 2026-11-12

Consulta para o transporte do CueDeck. Cobre três regras: uma pressão é um GO e a repetição automática do teclado não dispara outro; com um campo de texto focado, os atalhos não correm; o Panic é silêncio imediato, cancela o que ainda ia arrancar, e só um rearme volta a permitir GO; o bus de preview não entra no PA, e o click não cai no PA por substituição automática.

Este texto não altera código da aplicação. Não reabre a standby, a selecção, o alvo do ficheiro nem os campos do inspector, já fixados em `docs/research/praticas-janela-cues.md`. Descreve comportamento e aponta documentação pública. Não copia a interface do QLab nem código de terceiros.

As decisões são **adoptar**, **adaptar** ou **rejeitar**. Onde o contrato actual não chega ao que aqui fica escrito, vale esta página.

Fontes lidas nesta data: documentação pública do QLab 5, o resumo MIDI 1.0 da MIDI Association, a página do MultiPlay, o manual do Ableton Live 12, a nota da Pilz sobre rearme de paragem de emergência, e o comportamento de teclado no pin JUCE 9.0.5 já registado em `docs/research.md` (`d60b7a78030661574a615b586d9325ba7a7fa7dd`). O Windows e os UI Events entram como descrição da repetição de tecla, não como código a copiar.

## 1. Uma pressão é um GO; o campo de texto fica com a tecla

### O que está documentado

No Windows, `WM_KEYDOWN` repete-se enquanto a tecla está premida. Pode chegar mais do que uma mensagem destas antes do `WM_KEYUP`. O bit 30 de `lParam` vale 0 na primeira descida e 1 quando a tecla já estava em baixo: é isso que separa a pressão da repetição. Os bits 0–15 são a contagem de repetições dessa mensagem. A contagem não é cumulativa, e uma mensagem com contagem maior que 1 continua a ser uma mensagem. Página: [WM_KEYDOWN](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-keydown).

Os UI Events, Working Draft de 21 de Fevereiro de 2026, dão ao `KeyboardEvent` o atributo `repeat`: verdadeiro quando a tecla foi premida de forma sustentada. Manter a tecla em baixo repete `keydown` ao ritmo do sistema. A mesma frase está na MDN. Páginas: [UI Events](https://www.w3.org/TR/uievents/#dom-keyboardevent-repeat), [KeyboardEvent.repeat](https://developer.mozilla.org/en-US/docs/Web/API/KeyboardEvent/repeat).

No Qt 6, `QKeyEvent::isAutoRepeat()` é verdadeiro se o evento vem da repetição e falso se vem da pressão inicial. A própria página avisa que, num evento comprimido em que só parte é repetição, o resultado pode ser um ou outro. O Qt não entra no binário; `docs/research.md` já o rejeita como toolkit. Serve aqui só para nomear a mesma distinção. Páginas: [QKeyEvent](https://doc.qt.io/qt-6/qkeyevent.html), [ShortcutOverride](https://wiki.qt.io/ShortcutOverride).

O QLab 5 tem uma opção, só para o atalho de GO, que espera que a tecla suba antes de aceitar outro comando nessa tecla. Tem também um tempo mínimo entre GOs, com moldura à volta do botão, que ignora GOs chegados dentro desse intervalo. O tempo mínimo, incluindo a moldura, já foi rejeitado na consulta da janela de cues e não se reabre. O nome «re-arming GO» dessa opção é um trinco de teclado. Não é o rearme depois do Panic, que é a secção 2. Páginas: [Workspace Settings](https://qlab.app/docs/v5/fundamentals/workspace-settings/), [Keyboard Shortcuts](https://qlab.app/docs/v5/general/keyboard-shortcuts/).

No pin 9.0.5, o `WM_KEYDOWN` da janela chama `doKeyDown` só com o código virtual da tecla. Essa função não lê o bit 30. `KeyPress` não tem flag de repetição. Enquanto a tecla está em baixo, `keyPressed` pode ser chamado outra vez. A aplicação é que tem de guardar que a tecla já desceu e ignorar as chamadas seguintes até à subida.

Há dois caminhos no mesmo ficheiro. Quando um anfitrião entrega a tecla e há um alvo de texto focado, a mensagem pode ser traduzida para carácter e não passar por `doKeyDown`, para o anfitrião não engolir o espaço. Na janela própria, o `WM_KEYDOWN` chama `doKeyDown` na mesma. Nos dois casos a tecla chega ao componente focado. Um `TextEditor` normal fica com o espaço. Um só de leitura devolve falso para quase todas as teclas. Escape e Return só ficam no campo quando `consumeEscAndReturnKeys` está ligado; no pin, o valor inicial é verdadeiro. Uma tecla devolvida sobe ao pai. A regra tem de estar nos atalhos, e não só no que o campo decidir consumir. Ficheiros lidos nesse commit: [juce_Windowing_windows.cpp](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_gui_basics/native/juce_Windowing_windows.cpp), [juce_TextEditor.cpp](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_gui_basics/widgets/juce_TextEditor.cpp), [juce_TextEditor.h](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_gui_basics/widgets/juce_TextEditor.h), [juce_KeyPress.h](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_gui_basics/keyboard/juce_KeyPress.h).

O exemplo público do ShortcutOverride é um leitor em que o espaço pausa, excepto quando o foco está num campo de pesquisa: o campo fica com a tecla e o atalho não dispara. O critério WCAG 2.1.4 pede que um atalho feito só de carácter possa ser desligado, remapeado, ou ficar activo só com o componente focado, porque essa tecla dispara por acidente enquanto se escreve. O CueDeck é uma aplicação de secretária; o critério serve de motivo, não de especificação a implementar. Páginas: [ShortcutOverride](https://wiki.qt.io/ShortcutOverride), [Understanding SC 2.1.4](https://www.w3.org/WAI/WCAG22/Understanding/character-key-shortcuts.html).

`docs/contracts/commands.md` já diz que o GO é uma activação por pressão, que a repetição automática se ignora, e que os atalhos ficam desactivados enquanto um campo de texto tem foco.

### Decisão: adoptar

- Uma descida da tecla de GO é um GO. Os `WM_KEYDOWN` seguintes, com a mesma tecla ainda em baixo, não são outro GO. A contagem de repetição dentro de uma mensagem também não multiplica o GO.
- A tecla a subir limpa esse trinco. A descida seguinte é outro GO, sem tempo mínimo pelo meio.
- O mesmo vale para os outros atalhos de transporte, incluindo o do Panic: uma descida, uma activação.
- Um clique no botão é uma activação. A repetição de teclado não se aplica ao rato.
- Com um campo de texto focado, o campo recebe a tecla e nenhum atalho do CueDeck corre. Espaço escreve espaço. Escape faz o que o campo já faz com Escape, e não é Panic. O botão Panic e o botão GO continuam a ser activações de rato.
- Uma mensagem `Go` que não venha do teclado continua a ser um GO, sujeita ao rearme da secção 2. Esta página não acrescenta um tempo de protecção a MIDI nem a OSC.

Rejeitar a moldura e o intervalo mínimo entre GOs. Rejeitar uma opção à parte para «esperar que a tecla suba»: esse efeito já está na contagem da primeira descida. Rejeitar um ecrã de remapear atalhos neste passo. Rejeitar que o Escape seja sempre Panic enquanto se escreve o nome de uma cue.

## 2. Panic: silêncio já, sem seguimento, e rearme antes do próximo GO

### O que está documentado

No QLab 5, o Panic tem uma duração: as cues em reprodução descem e param nesse tempo. Um segundo Panic a meio dessa descida pára de imediato o que ainda estava a descer. Uma pressão de Escape é sempre Panic; duas pressões são hard stop. O atalho de Panic All não se muda. Essas páginas não descrevem um trinco depois do Panic. O GO continua a ser o gesto que arranca a cue em standby. Páginas: [Workspace Settings](https://qlab.app/docs/v5/fundamentals/workspace-settings/), [Keyboard Shortcuts](https://qlab.app/docs/v5/general/keyboard-shortcuts/).

Uma sequência no QLab 5 é o que um único GO arranca. Auto-follow faz a cue seguinte começar quando a anterior completou a acção. Uma cue partida não toca, mas o QLab tenta manter a sequência: respeita a espera e o auto-continue ou o auto-follow dessa cue. Nessa documentação, uma cue que não toca pode na mesma deixar passar a espera e o seguimento. Páginas: [Cue Sequences](https://qlab.app/docs/v5/fundamentals/cue-sequences/), [Workspace Status Window](https://qlab.app/docs/v5/tools/workspace-status-window/).

No resumo público do MIDI 1.0, All Sound Off (controller 120, valor 0) desliga os osciladores e põe os envelopes de volume a zero o mais cedo possível. All Notes Off (controller 123, valor 0) desliga os osciladores. Nenhuma das duas mensagens é um Note On. Página: [Summary of MIDI 1.0 Messages](https://midi.org/summary-of-midi-1-0-messages).

A nota da Pilz sobre a ISO 13850 e a Directiva 2006/42/CE, anexo I, 1.2.3, diz que repor o dispositivo de paragem de emergência não rearranca a máquina: só prepara o arranque. O arranque tem de ser um acto voluntário num comando feito para isso. O CueDeck não é uma máquina no sentido dessa directiva. O que se aproveita é a separação entre repor a paragem e dar a ordem de arranque. Página: [Pilz — emergency stop reset](https://www.pilz.com/en-INT/support/faq/standards/articles/180045).

`docs/contracts/commands.md` já diz que `Panic` é silêncio imediato, que tem prioridade sobre a fila, e que nenhum auto-follow antigo sobrevive, por identificadores de geração. Não nomeia um rearme, nem diz o que acontece a um GO que chegue depois do silêncio.

A consulta da janela de cues já fixou que Stop e Panic não contam como a cue a acabar sozinha, e portanto não disparam o auto-segue. Esta página não muda as três transições. Acrescenta o que acontece aos arranques que já estavam marcados, e o trinco até ao rearme.

### Decisão: adaptar

Adoptar o silêncio imediato e a invalidação do que ainda não começou. Adaptar o rearme a partir da regra de que repor a paragem não é a ordem de arranque.

- `Panic` põe já em silêncio o que está a soar. Não há rampa, nem duração de Panic. `StopAll` continua a ser a paragem com fade; esta página não o altera.
- `Panic` invalida as gerações dos arranques ainda não executados. Um auto-segue marcado para o fim da cue não chega a começar. O instante em que o áudio chegou a zero não completa a cue e não é um GO.
- `Panic` não move a standby e não arranca nenhuma cue.
- Depois do Panic o transporte fica desarmado. Chegar ao silêncio não rearma.
- `Rearm` é uma acção à parte. Só volta a permitir GO. Não chama `Go`, não move a standby e não emite áudio. Repetir `Rearm` com o transporte já armado também não emite áudio.
- Um GO que chegue desarmado é descartado. Não fica em fila para sair quando se rearma. A tecla que ainda esteja em baixo no momento do rearme não conta como GO: só uma descida nova, depois do rearme, ou um clique novo no botão.
- O botão visível é Rearmar. Não é a tecla de GO. Se mais tarde houver um atalho para Rearmar, segue a secção 1: uma descida, e nada enquanto um campo de texto tiver foco.
- Uma segunda ordem de Panic, com o transporte já desarmado, mantém o silêncio e mantém o desarme. Não é um modo diferente.

Rejeitar a duração de fade do Panic do QLab, e o duplo Escape como hard stop à parte. Rejeitar o modelo em que uma cue que não toca deixa na mesma o auto-follow e o auto-continue a cumprir o calendário. Rejeitar que o GO a seguir ao Panic esteja logo disponível, que é o que o QLab faz. Rejeitar usar o nome «re-arm» da opção de teclado do QLab para este trinco.

## 3. Preview fora do PA; click sem cair no PA

### O que está documentado

No QLab 5, auditionar é tocar a cue fora do contexto do espectáculo. Para cada tipo de saída, incluindo áudio, as definições de audition podem deixar a saída como está, cortá-la, ou mandá-la para outro patch. «Leave output unchanged» manda o áudio auditionado para o mesmo sítio da reprodução normal. O preview da cue seleccionada, na mesma página, pode ir para a saída normal ou para a de audition, conforme o comando. Página: [Auditioning Cues](https://qlab.app/docs/v5/tools/auditioning-cues/).

Se o patch de áudio não tem dispositivo, o QLab 5 avisa que não há para onde enviar o áudio. Se o dispositivo desaparece, o aviso pede para o ligar outra vez. A página não descreve o sinal a mudar sozinho para outro patch. Página: [Audio Output Patch Editor](https://qlab.app/docs/v5/audio/audio-output-patch-editor/).

O MultiPlay, já referência de uso em `docs/research.md`, diz que cada grupo de áudio pode ir para uma das placas estéreo disponíveis e que o preview pode ir para outra saída estéreo. Não se usa o código. Página: [MultiPlay](https://www.da-share.com/software/multiplay/).

No Ableton Live 12, a saída de cue tem de ser outra que não a Main. Com o cue ligado, o botão de cue ouve-se nessa saída. O activador da pista continua a decidir se a pista se ouve na Main. O cue é uma escuta à parte; não tira a pista da mistura principal. Páginas: [Mixing](https://www.ableton.com/en/manual/mixing/), [Monitoring in Ableton Live](https://help.ableton.com/hc/en-us/articles/360006569179-Monitoring-in-Ableton-Live-FAQ).

Para o click, a prática pública de palco é um caminho próprio, que não alimenta a mistura da sala. O guia de rider marca o click como «Never in house mix» e responde que o click não deve ser atribuído à mistura da sala, salvo acordo explícito e invulgar da produção. Outro guia põe o click num bus que não alimenta as saídas de frente de sala; as saídas de PA saem só do main. Um terceiro diz que o click tem uma saída física nunca atribuída ao main, e que pôr o click todo de um lado de um par estéreo não o isola: se alguém soma o par para mono, o click chega ao público. Páginas: [Playback tracks tech rider](https://techrider.live/learn/tutorials/playback-tracks-tech-rider), [Click track bleed](https://www.iemrig.com/guides/click-track-bleed), [Backing tracks and click](https://www.steelcountrylive.com/blog/backing-tracks-click-separate-outputs).

`docs/contracts/graph.md` já diz que o preview nunca é enviado automaticamente ao PA, que o click e a guia nunca caem no PA por fallback, e que um dispositivo em falta é um erro explícito, sem fallback silencioso para outro dispositivo. A soma de dois buses no mesmo canal físico, quando existe, é explícita.

O gesto que põe áudio no bus de preview não se decide aqui. A consulta da janela de cues já rejeitou o preview como efeito de seleccionar uma linha da biblioteca.

### Decisão: adoptar

- O áudio do bus de preview não é somado ao bus de PA. Não há envio automático de um para o outro. Não há modo «usar a mesma saída do espectáculo».
- Se o destino do preview falta ou não está atribuído, o preview fica em silêncio e o operador vê o erro. O PA não recebe esse áudio por substituição.
- O click e a guia são um bus próprio. Não são um canal do par do PA, nem um envio a partir da mistura do espectáculo, nem um lado desse par.
- Se o destino do click falta ou não está atribuído, o click fica em silêncio e o operador vê o erro. O software não o escreve no PA para «ainda se ouvir».
- A soma explícita já prevista no contrato do grafo, escrita na matriz pelo operador, não é substituição automática e não é criada por esta falha. Esta página não a apaga nem a acrescenta.

Rejeitar, para o preview, «Leave output unchanged» e o modelo em que a escuta de cue deixa a pista na mistura principal. Rejeitar, para o click, o par estéreo da sala como destino de recurso quando a saída dedicada não existe.

## Encaminhamento

- Frontend: uma descida da tecla é um GO; a repetição não conta. Com um campo de texto focado, o campo fica com a tecla e nenhum atalho corre, incluindo Escape. Os botões GO e Panic continuam a funcionar com o rato. Depois do Panic, mostrar o transporte desarmado e um botão Rearmar.
- Backend: `Go` só na primeira descida e só armado; GO desarmado descarta-se e não fica em fila. `Panic` corta já o áudio, invalida gerações futuras, não move a standby e desarma. `Rearm` só permite o GO seguinte; não chama `Go`. Preview não soma no PA. Click sem destino fica mudo, com erro explícito, sem cair no PA.
- Tester: manter a tecla de GO não dispara segunda vez; soltar e premir dispara uma. Num campo de texto, espaço e Escape não disparam GO nem Panic. Panic cala o que soa e impede um auto-segue ainda não começado. Rearmar não arranca a cue; uma pressão nova de GO, depois disso, é que pode. Preview e click em falta não aparecem no PA.
- Evaluator: confirmar que não há intervalo mínimo com moldura, nem fade de Panic, nem duplo Escape como segundo modo, e que o rearme do Panic não é a opção de tecla do QLab. Confirmar que o preview não usa a saída do espectáculo e que o click não entra no PA por substituição automática. Sem código de terceiros.

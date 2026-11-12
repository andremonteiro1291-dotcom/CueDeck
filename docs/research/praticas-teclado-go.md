# Práticas do teclado de GO

Data: 2026-11-12

Consulta para o atalho de GO do CueDeck. Este texto não altera código da aplicação. Não copia interface nem código de terceiros.

As decisões são **adoptar**, **adaptar** ou **rejeitar**. `docs/contracts/commands.md` já diz que o GO é uma activação por pressão, que a repetição automática do teclado se ignora, e que os atalhos ficam desactivados enquanto um campo de texto tem foco. Esta página fixa o que isso quer dizer.

## 1. Uma pressão física é um GO

### O que está documentado

No QLab 5, o atalho por omissão do botão GO é a barra de espaço. O mesmo atalho acciona o botão qualquer que seja o rótulo visível. Há uma opção, só para esse atalho, chamada «Require a "key up" before re-arming GO»: se estiver ligada, o QLab espera que a tecla suba antes de aceitar outro comando nessa tecla. A documentação apresenta-a como defesa contra teclados pouco fiáveis e comutadores KVM, não como a regra de omissão. No mesmo sítio, «Minimum time required between each GO» pode ser zero ou mais. Com um tempo maior que zero, uma moldura marca o botão e os GOs chegados nesse intervalo são ignorados. Esse intervalo cobre o clique no botão, o atalho, e mensagens MIDI, MSC e OSC que disparam o GO. Não cobre triggers de cue nem GO por AppleScript.

Páginas: [Keyboard Shortcuts](https://qlab.app/docs/v5/general/keyboard-shortcuts/), [Workspace Settings](https://qlab.app/docs/v5/fundamentals/workspace-settings/).

No Windows, `WM_KEYDOWN` repete-se enquanto a tecla está em baixo, antes de `WM_KEYUP`. Os bits 0–15 contam repetições dessa mensagem; o bit 30 vale 1 se a tecla já estava em baixo e 0 na primeira transição de subida para descida. A Microsoft diz para usar esse bit para distinguir a primeira descida de uma descida repetida.

Página: [WM_KEYDOWN](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-keydown).

Na referência do JUCE, `Component::keyPressed` é chamado no componente com foco de teclado. Devolver verdadeiro consome o evento. A página não traz uma marca de «esta chamada é repetição». `KeyPress::isKeyCurrentlyDown` diz se uma tecla está em baixo, sem olhar a modificadores. `keyStateChanged` avisa que uma tecla desceu ou subiu, e aponta para esse método para saber qual. Num relatório do fórum, `keyPressed` e `keyStateChanged` continuam a ser chamados enquanto a tecla se mantém em baixo.

Páginas: [juce::Component](https://docs.juce.com/develop/classjuce_1_1Component.html), [juce::KeyPress](https://docs.juce.com/develop/classjuce_1_1KeyPress.html), [relato no fórum](https://forum.juce.com/t/controlling-when-repaint-triggers-in-a-component/60114).

No CueDeck, `MainComponent::keyPressed` trata cada `spaceKey` como GO e cada `escapeKey` como Panic. Não olha se a tecla já estava em baixo, nem se um campo de texto tem foco.

### Decisão: adoptar

- A passagem da tecla de GO de cima para baixo é um GO. Enquanto essa tecla se mantém em baixo, novas chamadas não são outro GO. Uma mensagem cujo contador de repetição seja maior que um continua a ser um só GO, se for a primeira descida.
- A tecla a subir limpa o trinco. A descida seguinte é outro GO, sem tempo mínimo pelo meio.
- O mesmo vale para os outros atalhos de transporte: uma descida, uma activação.
- Um clique no botão GO é outra activação, uma por clique. Não é repetição de teclado. Esta página não põe intervalo mínimo em rato, MIDI nem OSC.

Rejeitar a moldura e o tempo mínimo entre GOs. Rejeitar uma opção para «esperar que a tecla suba»: no CueDeck esse efeito é a regra, não um visto. Rejeitar multiplicar o GO pelo contador de repetição do `WM_KEYDOWN`.

## 2. Com um campo de texto focado, os atalhos não correm

### O que está documentado

O critério WCAG 2.1.4 pede que um atalho feito só de caracteres possa ser desligado, remapeado para incluir uma tecla não imprimível, ou ficar activo só quando o componente desse atalho tem foco. A intenção escrita é reduzir disparos acidentais, em especial ao escrever ou com entrada por voz. O terceiro remédio do critério é o inverso de um GO global: o atalho só existe com o componente focado. Não é a regra desta aplicação.

Página: [Understanding SC 2.1.4](https://www.w3.org/WAI/WCAG22/Understanding/character-key-shortcuts.html).

No JUCE 9.0.5 pinado (`d60b7a78030661574a615b586d9325ba7a7fa7dd`), `TextEditor::keyPressed` devolve falso em quase todas as teclas se o campo for só de leitura. Num campo editável, um carácter com código maior ou igual ao espaço é inserido, e a função devolve verdadeiro: o espaço fica no texto. Escape e Return só são consumidos quando `consumeEscAndReturnKeys` está ligado; no cabeçalho desse commit o valor inicial é verdadeiro. Se a função devolve falso, a tecla pode subir ao pai. `keyStateChanged`, com a tecla a descer, está escrito para não reencaminhar o evento ao pai, excepto Alt+F4 no Windows e o caso em que Escape ou Return estão desligados desse consumo.

Ficheiros lidos nesse commit: [juce_TextEditor.cpp](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_gui_basics/widgets/juce_TextEditor.cpp), [juce_TextEditor.h](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_gui_basics/widgets/juce_TextEditor.h).

O inspector e a biblioteca já têm `TextEditor` para o nome, os tempos e a pesquisa.

### Decisão: adoptar

A regra vive na camada dos atalhos, antes de qualquer comando. Não depende de o campo consumir a tecla.

- Com um `TextEditor` focado, nenhum atalho do CueDeck corre. A tecla pertence ao campo.
- Espaço escreve espaço num campo editável. Não é GO.
- Escape faz o que o campo já faz com Escape. Não é Panic.
- Um campo só de leitura, que devolve a tecla, também não dispara GO nem Panic.
- Os botões GO e Panic continuam a responder ao rato, mesmo com um campo focado.

Rejeitar, neste passo, um ecrã para desligar ou remapeiar atalhos. O critério WCAG fica como motivo do acidente, não como lista a cumprir. Rejeitar que o atalho de GO só exista quando o botão GO tem foco.

## Encaminhamento

Frontend: uma descida da tecla de GO é um GO; repetições com a tecla ainda em baixo não contam. Soltar e premir outra vez é um GO novo, sem espera. Com um campo de texto focado, o campo fica com a tecla e nenhum atalho corre, incluindo Escape. Os botões GO e Panic seguem a funcionar com o rato.
Backend: `Go` vindo do teclado só na transição de tecla solta para tecla premida. Um contador de repetição maior que um não multiplica o comando. `Go` de rato, MIDI ou OSC não leva esta trava de teclado nem um tempo mínimo.
Tester: manter a barra de espaço premida não dispara um segundo GO; soltar e premir dispara um. Num campo de nome, de tempo ou de pesquisa, espaço não é GO e Escape não é Panic. Clicar em GO com esse campo ainda focado dispara um GO.
Evaluator: confirmar que não há moldura nem intervalo mínimo entre GOs, que a espera pela subida da tecla não é uma opção, e que o atalho não depende de o `TextEditor` consumir a tecla.

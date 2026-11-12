# Práticas dos modos de trabalho

Data: 2026-11-12

Consulta para os três modos do prompt do CueDeck: Preparação, Espetáculo e Ensaio. Este texto não altera código. Não copia a interface do QLab.

Os modos são exclusivos. O preset de ecrã «Espetáculo tátil» e os presets Timeline e Mixer são disposição de painéis, não um quarto modo de operação. Entrar num modo não dispara GO, não faz Stop e não faz Panic.

Referência pública: [The Workspace](https://qlab.app/docs/v5/fundamentals/workspace/), [The Inspector](https://qlab.app/docs/v5/fundamentals/inspector/), [Keyboard Shortcuts](https://qlab.app/docs/v5/general/keyboard-shortcuts/), [The Tools Menu](https://qlab.app/docs/v5/tools/tools-menu/), [Transport Cues](https://qlab.app/docs/v5/other-cues/transport-cues/), [Workspace Status](https://qlab.app/docs/v5/tools/workspace-status-window/).

O QLab tem dois modos. Edit é o de omissão. Show desliga o inspector, a barra de ferramentas, a caixa de ferramentas, Load to Time, a procura, e acrescentar, apagar, mover ou editar cues com rato e teclado. Não desliga sair da aplicação, abrir, fechar e guardar, a tecla Escape, nem ver e mudar as definições do workspace. O manual diz que Show evita mudanças acidentais e não é uma trava contra mudanças deliberadas: AppleScript e OSC ainda editam. A lista do que Show desliga não inclui o botão GO nem o atalho de espaço. Load to Time, desligado em Show, prepara a cue em standby para arrancar num instante sem o manual dizer que grava esse instante como início da cue. Mover o playhead para uma cue também não é uma edição das propriedades. Os avisos aparecem num separador e num ícone do rodapé, não numa janela que tome o GO. Uma cue partida não toca, mas o QLab tenta manter a sequência à volta dela. Essa parte já não é a regra do CueDeck.

## Preparação

É o modo de omissão ao abrir um projecto. Abrir não toca, como o contrato de comandos já diz.

Editam-se cues, ordem, ficheiros, routing, plugins e dispositivos. As regras das páginas de cues, de preview e de teclado mantêm-se: seleccionar não toca, o GO é a standby, e um campo de texto focado fica com a tecla.

Não grava sozinho um salto ou um instante de ensaio. Não esconde o GO.

Decisão: **adoptar**. Corresponde ao Edit do QLab, com os nomes e os painéis do CueDeck. Não se copia a barra de ferramentas nem a caixa de tipos.

## Espetáculo

Controlos de transporte e de nível maiores, legíveis à distância. O botão GO e o Panic estão sempre no ecrã. Fechar painéis não os leva. Nenhum aviso do espectáculo abre uma caixa modal nem tira o foco ao GO. Ficheiro em falta, cue partida e dispositivo em falta ficam numa faixa de estado. O GO dessa cue partida continua a não tocar e a não avançar a standby, como em `docs/research/praticas-janela-cues.md`. Um aviso não faz a sequência saltar por cima da cue.

Edição estrutural bloqueada no dispatcher, não só escondida: apagar, criar, reordenar, substituir ficheiros, e mudar o grafo ou os dispositivos. Uma ordem OSC ou MIDI com esse efeito é recusada. Faders, mute e o transporte continuam. Mudar de dispositivo ou reiniciar hardware fica bloqueado; só entra depois de sair do modo. Guardar o projecto é permitido e só escreve o que o modo deixa mudar.

O atalho de GO segue `docs/research/praticas-teclado-go.md`: uma descida, e a tecla não dispara se um campo numérico de fader tiver foco. O botão em si permanece carregável.

Não faz: não pede confirmação para o Panic; não desliga o GO por um intervalo mínimo; não trata Show do QLab como fechadura só visual.

Decisão: **adaptar**. O bloqueio e o GO sempre presente adoptam-se. A trava é real, ao contrário do OSC do QLab. Os avisos não modais são a faixa de estado, não o separador de Warnings.

## Ensaio

Serve para começar numa cue ou num instante, experimentar as transições gravadas e saltar secções. Nada disto escreve o espectáculo.

A standby de sessão e o instante de arranque vivem fora do ficheiro. Não alteram `startSec`, a transição, nem a cue de abertura gravada. Uma secção saltada é ignorada pelo GO e pelo auto-segue desta sessão; as flags gravadas ficam. Sair de Ensaio deita fora esses desvios. Guardar durante o Ensaio não os leva para o projecto.

As transições Manual, Auto-continua e Auto-segue correm como estão gravadas, sobre o que a sessão não saltou. Click e preview continuam fora do PA.

Não faz: não desbloqueia apagar cues nem mudar dispositivos. Não transforma o salto numa edição de Preparação. Não usa a opção «quando o workspace abre, arrancar a cue número» como memória do ensaio.

Decisão: **adaptar**. O QLab não tem este terceiro modo. Load to Time e mover o playhead só ilustram um arranque temporário. No CueDeck isso é sessão, e está disponível em Ensaio em vez de ficar desligado fora da edição.

## Encaminhamento

Frontend: três modos exclusivos, Preparação por omissão. Espetáculo aumenta GO, Panic e faders, deixa-os visíveis, e mostra avisos numa faixa que não tapa o GO. Ensaio mostra a standby de sessão, o instante e as secções saltadas como temporários. Presets de painel não são modos.
Backend: em Espetáculo o dispatcher recusa criar, apagar, reordenar, substituir ficheiros e mudar grafo ou dispositivos, também por OSC e MIDI. Faders e transporte passam. Ensaio guarda standby, instante e saltos só na sessão; Save e sair do modo não os escrevem no projecto. Trocar de modo não faz GO, Stop nem Panic.
Tester: em Espetáculo, apagar uma cue e mudar de dispositivo falham, o GO continua no ecrã, e um ficheiro em falta não abre diálogo. Em Ensaio, começar na cue 10 e saltar uma secção não muda o ficheiro gravado; sair do modo repõe a standby gravada. Abrir o projecto não toca.
Evaluator: confirmar que não há trava só visual, que o OSC em Espetáculo não edita a estrutura, e que Load to Time não ficou como gravação do início da cue.

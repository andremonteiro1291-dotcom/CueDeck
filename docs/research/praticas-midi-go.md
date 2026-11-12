# Práticas de MIDI para GO, Stop, Panic e standby

Data: 2026-11-12

Consulta para quatro notas de controlo do CueDeck. Este texto não altera código. Não fixa números de nota de fábrica e não copia o ecrã de MIDI do QLab.

O GO continua a disparar a cue em standby, uma vez, sem mudar a selecção. Stop é o Stop com fade. Panic é o silêncio imediato. Estas quatro notas são transporte: em Espetáculo passam, e não criam, apagam nem reordenam cues.

## A nota que sobe não é outro comando

A especificação MIDI 1.0 trata de duas formas iguais de soltar uma nota: Note Off (`8n`) ou Note On (`9n`) com velocidade 0. O receptor tem de reconhecer as duas e tratá-las como o mesmo gesto. A tabela de estado diz que em `9n` uma velocidade 0 é Note Off. A velocidade 64, no mesmo quadro, é a nota de quem não mede velocidade, não é um soltar.

Documento: [MIDI 1.0 Detailed Specification 4.2.1](https://ccrma.stanford.edu/~esteban/teaching/McGill_MUMT306/M1_v4-2-1_MIDI_1-0_Detailed_Specification_96-1-4.pdf) (MMA, revisão de Fevereiro de 1996). O resumo público lista Note On e Note Off sem repetir a regra da velocidade 0: [Summary of MIDI 1.0 Messages](https://midi.org/summary-of-midi-1-0-messages).

No JUCE 9.0.5 pinado, `MidiMessage::isNoteOn` por omissão devolve falso num Note On de velocidade 0, e esse caso conta como note-off. `isNoteOff` por omissão devolve verdadeiro para esse Note On. Cabeçalho: [juce_MidiMessage.h nesse commit](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_basics/midi/juce_MidiMessage.h). A referência descreve o mesmo parâmetro: [juce::MidiMessage](https://docs.juce.com/master/classjuce_1_1MidiMessage.html).

### Decisão: adoptar

Um Note On com velocidade de 1 a 127 é a pressão. Note On com velocidade 0 e Note Off são o soltar. O soltar não dispara GO, Stop, Panic nem a mudança de standby. Outro Note On da mesma nota, ainda sem soltar, também não. O Note On seguinte, depois do soltar, é outro comando. A velocidade não escolhe o comando: qualquer valor de 1 a 127 serve.

Rejeitar disparar o comando nas duas mensagens do par. Rejeitar ler a velocidade 0 como GO com força zero, ou como a velocidade 64 da tabela.

## O que cada nota faz

O QLab deixa mapear Note On, Note Off, Program Change e Control Change a controlos do workspace, com canal escolhido ou «qualquer», e com um intervalo de velocidade. Em MSC, GO sem número arranca a cue em standby e avança o playhead. STANDBY+ e STANDBY- só movem o playhead. A página de definições aponta ALL_OFF para Panic. A página de MIDI diz que ALL_OFF pára as cues em reprodução e que o STOP do MSC é pausa, apesar do nome. Páginas: [Using MIDI and MSC](https://qlab.app/docs/v5/networking/using-midi-and-msc/), [Workspace Settings](https://qlab.app/docs/v5/fundamentals/workspace-settings/).

Não há números de nota normalizados nessas páginas. O mapeamento aprende-se.

### GO

A nota de GO equivale a uma pressão de GO: dispara a standby uma vez e avança segundo a transição já documentada. Não toca uma cue partida e não avança a standby nesse caso.

Não faz: não usa a selecção do inspector; não pára as outras cues; não corre no soltar.

### Stop

A nota de Stop é o Stop com fade de todas as instâncias, o `StopAll` do contrato. Não é a pausa a que o QLab reduz o STOP do MSC.

Não faz: não é Panic; não apaga a standby; não corre no soltar.

### Panic

A nota de Panic é o Panic do CueDeck: silêncio imediato e gerações futuras invalidadas. Não é o fade de pânico do QLab. Se mais tarde houver MSC, ALL_OFF cai aqui, não no Stop.

Não faz: não rearma; não corre no soltar.

### Armar a standby

A nota avança a standby uma cue, no sentido do STANDBY+ do MSC. Não toca. Não muda a selecção. Na última cue fica onde está e mostra aviso não modal, sem voltar ao início e sem GO.

Não faz: não é a cue Arm do QLab, que habilita uma cue desarmada. Não é Load. Não grava a cue de abertura.

### Decisão: adaptar

As quatro notas adoptam-se, cada uma com a sua nota, canal e porta aprendidos. Sem nota atribuída, a mensagem não faz nada. O canal de escuta é um só; «qualquer canal» fica desligado até o operador o escolher. Clock, MTC e Active Sensing não são estas notas.

Rejeitar o STOP do MSC como Stop do CueDeck. Rejeitar Note Off como segundo atalho destas quatro. Rejeitar uma tabela fixa de notas.

## Sem ciclo de retorno

Um cabo ou um Thru que devolve a saída à entrada repete a mensagem sem fim. A Morningstar descreve o caso: OUT ligado ao IN dos dois lados, ou Thru ligado, e a mensagem regressa ao controlador. A protecção é não reenviar o que entrou. Páginas: [What is a MIDI Loop?](https://help.morningstar.io/en/article/what-is-a-midi-loop-weitw3/), [Windows MIDI Services — loopback feedback](https://microsoft.github.io/MIDI/kb/loopback-feedback-protection/).

O mute automático de um loopback do Windows MIDI Services não é a protecção do CueDeck. Esse componente pode nem estar instalado. Serve só como descrição do acidente.

### Decisão: adoptar

MIDI Thru fica desligado. O que o CueDeck envia numa porta não volta a entrar nessa porta como GO, Stop, Panic ou standby. Se o sistema devolver essa mensagem, o mapeamento ignora-a. Um LED de retorno, quando existir, sai por um caminho que esta escuta não trata como pressão. Até lá, estas quatro notas não enviam Note On de volta.

Rejeitar Thru ligado por omissão. Rejeitar contar com o mute do Windows MIDI Services.

## Encaminhamento

Frontend: quatro aprendizagens, GO, Stop, Panic e armar standby, com porta, canal e nota. Mostrar que o soltar não é comando. Thru aparece desligado. Sem nota aprendida, o monitor não sugere um número de fábrica.
Backend: `isNoteOn()` sem tratar velocidade 0 como pressão. Note On 1–127 dispara uma vez; Note On 0 e Note Off não disparam. Outro Note On da mesma nota antes do soltar ignora-se. GO, StopAll com fade e Panic são os comandos já existentes. Armar standby só avança a standby e não toca. Mensagem que o CueDeck acabou de enviar na mesma porta não reentra. Thru desligado.
Tester: um Note On e o Note On 0 seguinte contam como um GO, um Stop ou um Panic, não dois. Note Off também não repete. A nota de standby muda a standby e não soa; a selecção fica. Devolver a saída à entrada não dispara outra vez. Clock e MTC não disparam GO.
Evaluator: confirmar que o STOP do MSC não ficou como Stop, que a velocidade 0 não é GO, e que o Thru não ficou ligado à espera do mute do Windows MIDI Services.

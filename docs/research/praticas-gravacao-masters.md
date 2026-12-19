# Práticas de gravação dos masters

Data: 2026-11-12

Consulta para gravar só os buses master, sem o canal de LTC, para um ficheiro novo, com cancelamento, e sem a reprodução parar se o disco encher. Este texto não altera código. A regra está na secção 20 de `docs/plans/Prompt_Cursor_Audio_Show_Windows.md`, com o LTC na secção 18.

## O que se grava

O LTC é um sinal de áudio num canal dedicado, não é o programa. Uma descrição pública trata-o como sinal tipo áudio numa via própria: [SMPTE Timecode](https://the-audio-video-company.com/education/codes-standards/smpte-timecode). A secção 18 do prompt proíbe misturá-lo com a música e incluí-lo, por omissão, na gravação dos masters musicais. A entrada de LTC também não é uma gravação de microfones.

### No arranque

Grava-se o bus master que o operador escolheu. O ponto por omissão é depois do fader e dos inserts, e antes da conversão para o dispositivo. Pré-fader só se a opção estiver identificada e ligada. Um ficheiro por master, ou um multicanal com mapa escrito no ficheiro. O nome é novo e único. Não se substitui uma toma já existente.

O canal de LTC não entra nesse ficheiro. Se o LTC sai por um canal físico ao lado do PA, a gravação leva o bus lógico do master, não a mistura já somada no dispositivo.

Abrir um projecto não começa a gravar.

### Não grava

Não grava cues soltas, a entrada de LTC, nem microfones. Click e preview só entram se o operador os marcar; não estão na seleção inicial. Panic não é, por omissão, o fim da gravação: o som de palco cala e a toma continua, para ficar o incidente. Essa continuação desliga-se numa opção visível.

### Decisão: adoptar

A seleção de masters, o ponto pós-fader e a exclusão do LTC adoptam-se. Rejeitar BWF como obrigatório neste passo: só entra se o chunk estiver implementado de forma válida. Marcas de cue ficam num sidecar, não dentro do WAV, enquanto o contentor não as tiver.

## Ficheiro novo e cancelável

O RIFF/WAVE endereça o tamanho com 32 bits, logo cerca de 4 Gbyte. O EBU Tech 3306 reserva um chunk `JUNK` do tamanho de `ds64` e, se a gravação passa esse limite, troca `JUNK` por `ds64` e `RIFF` por `RF64` sem recomeçar o ficheiro. Documento: [Tech 3306 v1.1](https://tech.ebu.ch/docs/tech3306v1_1.pdf).

O formato é WAV a 24 bit ou float32, à taxa do motor.

### Parar e cancelar

Parar fecha a toma: os cabeçalhos escrevem-se num worker e o ficheiro fica utilizável. Cancelar também sai do worker, apaga o ficheiro novo ainda incompleto e não pergunta com uma caixa que tape o GO. Nenhum dos dois gestos pára a reprodução nem o GO.

Um ficheiro a quem falte o fecho, por corte de energia, recupera-se quando os dados já escritos chegarem para isso. Não se apresenta como toma fechada.

### Decisão: adaptar

O ficheiro novo, único, e o cancelamento sem parar o espectáculo adoptam-se. O salto para RF64 adopta o método do EBU. Se o escritor usado não fizer essa troca de forma verificada, a gravação pára com aviso antes dos 4 Gbyte, em vez de corromper o WAV. A reprodução segue. Rejeitar partir a toma em vários ficheiros sem o operador o ver.

## Disco cheio

A escrita em disco não pode ir no callback de áudio. O Ardour separa o callback em tempo real da thread que faz a E/S de disco e o trabalho que não tem prazo certo: [Transport Thread Design](https://ardour.org/transport_threading.html).

Cada stream tem um FIFO para um worker. O destino confirma-se antes de armar: pasta que se possa escrever e espaço acima de zero. Se o disco enche ou atrasa, o worker deixa de escrever, conta as amostras perdidas e mostra aviso não modal. O callback não espera pelo disco. O áudio do espectáculo não pára. O que já foi escrito fecha-se, se der, para se poder recuperar.

### Decisão: adoptar

Disco cheio ou lento pára a gravação, não a reprodução. Rejeitar `write` no callback. Rejeitar um diálogo modal à espera de espaço. Rejeitar encher o FIFO até bloquear o motor.

## Encaminhamento

Backend: gravar só os masters escolhidos, pós-fader e pós-inserts, antes do dispositivo. O canal de LTC não entra. Ficheiro WAV novo, 24 bit ou float32, à taxa do motor; RF64 pela troca `JUNK`/`ds64`, ou parar com aviso antes de 4 Gbyte. FIFO e worker. Disco cheio para a escrita, fecha o que der, e não bloqueia o callback nem o GO. Parar finaliza; cancelar apaga o ficheiro novo incompleto. Panic não pára a toma, salvo opção.
Frontend: escolher masters, com click e preview desligados até serem marcados, e sem uma opção de «incluir LTC». Mostrar destino, nome único, tempo, espaço e overrun. Parar e cancelar não são modais. Aviso de disco sem tirar o GO.
Tester: uma toma de PA não contém o canal de LTC nem uma cue que não esteja nesse master. Cancelar remove o ficheiro novo e o som continua. Encher o disco, ou um writer que não acompanha, para a gravação, mostra aviso e o GO segue. Abrir o projecto não grava. Panic cala o palco e a toma continua.
Evaluator: confirmar que não há escrita de disco no callback, que o LTC não foi misturado no master por omissão, e que um WAV perto de 4 Gbyte não fica com tamanho RIFF inválido.

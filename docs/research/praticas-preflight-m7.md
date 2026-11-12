# Práticas de preflight antes do load-in

Data: 2026-11-12

Consulta para o painel de preflight de um espectáculo em Windows. O prompt põe esta lista junto do M6 (configurações, preflight e gravação). Este ficheiro é a lista a implementar; não altera código. O painel não é modal: não tapa o GO, não pede «OK» para continuar, e não fica com o teclado. O QLab separa cues partidas, avisos que quebram o espectáculo, avisos que não quebram, e hardware desaparecido, numa lista à parte do botão GO. Página: [Workspace Status](https://qlab.app/docs/v5/tools/workspace-status-window/). O CueDeck não copia o resto dessa página: uma cue partida não deixa a sequência seguir.

Há dois graus. **Erro bloqueante:** aquele caminho não está em condições; o painel diz o nome e o GO desse caminho não finge que está. **Aviso:** o operador vê e pode seguir. Nenhum dos dois escolhe outro dispositivo, outro formato ou o PA por conta própria.

## Dispositivos, taxa e buffer

Cada endpoint abre pelo identificador estável. Se falta, o nome gravado continua na linha, o áudio desse lado fica mudo, e não entram os altifalantes do portátil. `initialise` com `selectDefaultDeviceOnFailure` verdadeiro faria exactamente esse salto; no CueDeck fica falso. Página: [juce::AudioDeviceManager](https://docs.juce.com/master/classjuce_1_1AudioDeviceManager.html).

A linha mostra a sample rate e o buffer que o dispositivo **abriu**, não os números pedidos. Se diferem do projecto, é erro bloqueante até o operador aceitar os valores reais. Exclusivo ocupado (`AUDCLNT_E_DEVICE_IN_USE`) ou formato recusado não passa sozinho a partilhado. Página: [IAudioClient3::InitializeSharedAudioStream](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient3-initializesharedaudiostream).

Click ou preview nos mesmos canais do PA é erro bloqueante. Não há fallback para palco nem broadcast.

### Decisão: adoptar

O erro nomeado e a recusa de fallback adoptam-se. Rejeitar mostrar a taxa pedida quando a aberta é outra.

## Relógio secundário

Dois endpoints sem relógio de hardware comum não estão alinhados à amostra. A linha diz «relógios independentes; fase não garantida». Não há um visto verde de sincronismo. LTC ou MTC não contam como esse relógio: não acertam os osciladores das interfaces. Só uma interface multicanal, ou placas presas por word clock e vistas como um driver, pode ser descrita como relógio comum, e mesmo aí a frase é a do que foi medido, não uma garantia.

### Decisão: adoptar

A honestidade do segundo relógio é um aviso permanente, não um erro que impeça o GO do PA. Rejeitar um único indicador «sync» para os dois casos.

## Pasta de gravação

Se a gravação está armada, a pasta tem de existir, aceitar escrita, e ter espaço livre para o utilizador do processo. `GetDiskFreeSpaceExW` devolve esse valor; não se corta a 32 bits. Página: [GetDiskFreeSpaceExW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-getdiskfreespaceexw). Espaço zero ou pasta que não se escreve é erro bloqueante **da gravação**: a toma não começa. A reprodução não pára. Se a gravação não está armada, a pasta em falta é aviso.

### Decisão: adoptar

## Rearme do Panic

Depois do Panic o transporte fica desarmado. O GO que chegar é descartado e não fica à espera. Rearmar só volta a permitir o GO; não dispara a standby. Não é a opção do QLab «esperar que a tecla suba», que é outro trinco, descrito em [Workspace Settings](https://qlab.app/docs/v5/fundamentals/workspace-settings/). A separação entre repor a paragem e dar a ordem de arranque está em `docs/research/praticas-transporte-panic.md`.

No preflight, «desarmado» é erro bloqueante do GO até haver Rearmar. O botão Rearmar não é um GO.

### Decisão: adoptar

## Painel

A lista cabe ao lado do transporte e pode recolher. Actualiza-se ao mudar um dispositivo e ao entrar em Espetáculo. Cada linha tem grau, nome do endpoint ou da cue, e a frase do que ficou por fazer. Não abre diálogo. Não rouba o foco a um campo. O GO e o Panic continuam carregáveis.

Ficheiros de cue em falta listam-se como erro dessa cue. O GO dela não toca e não avança a standby. As outras cues não herdam o caminho.

### Decisão: adaptar

A lista não modal, com graus diferentes, adopta-se a partir do QLab. Rejeitar a sequência que continua através da cue partida. Rejeitar um assistente que obrigue a fechar a janela antes do GO.

## Encaminhamento

Frontend: painel não modal, recolhível, sem foco roubado. Duas gravidades. Mostrar taxa e buffer abertos, o nome do dispositivo em falta, «relógios independentes» sem visto de sync, pasta de gravação, e «desarmado» com Rearmar separado do GO.
Backend: `PreflightService` lê endpoints, formato aberto, canais de click/preview contra o PA, espaço com `GetDiskFreeSpaceExW`, e o trinco do Panic. Não altera routing. Erro bloqueante não escolhe outro dispositivo nem passa exclusivo a partilhado.
Tester: dispositivo do PA em falta não soa nos altifalantes e o GO continua visível. Taxa diferente da pedida não aparece como se fosse a do projecto. Dois relógios soltos não ficam «em sync». Gravação armada sem pasta não começa a toma e o som segue. Com Panic por rearmar, o GO não dispara; Rearmar também não. Cue sem ficheiro não deixa a seguinte partir sozinha.
Evaluator: confirmar que o painel não é modal, que não há fallback silencioso, e que o rearme do Panic não foi implementado como a espera de tecla do QLab.

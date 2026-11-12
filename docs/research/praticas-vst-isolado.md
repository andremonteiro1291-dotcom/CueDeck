# Práticas de VST3 isolado

Data: 2026-11-12

Consulta para alojar plugins VST3 fora do processo do espectáculo, e para o que o host actual ainda é. Este texto não altera código. O `PluginHostController` abre o editor de prova e, se existir, um VST3 de sistema dentro do processo CueDeck. O ADR 0002 deixa o isolamento de crash para M4. O prompt pede primeiro um host em processo, identificado como tal, e só depois um modo isolado com IPC de áudio já reservado, latência conhecida e um watchdog fora da thread de áudio.

Um plugin carregado no processo do anfitrião parte o áudio desse processo se cair. O Bitwig descreve o contrário: os plugins correm noutro processo, e um crash não leva o projecto. Os modos vão de «dentro do motor» (menos memória, um plugin pode derrubar todo o áudio) até um processo por instância (mais memória, o mais separado). No meio há um processo único para todos, um por fabricante, e um por plugin, com as instâncias desse plugin juntas. Páginas: [Plug-in Hosting & Crash Protection](https://www.bitwig.com/learnings/plug-in-hosting-crash-protection-in-bitwig-studio-20/), [What is plug-in crash protection?](https://www.bitwig.com/support/technical_support/what-is-plug-in-crash-protection-26/).

`AudioPluginInstance::getLatencySamples` devolve o atraso, em amostras, que o processador impõe ao áudio que o atravessa. Página: [juce::AudioPluginInstance](https://docs.juce.com/develop/classjuce_1_1AudioPluginInstance.html). Esse número é o que o plugin declara. Não inclui a ida e a volta de um processo separado, nem prova que o valor esteja certo antes de `prepareToPlay`. Há plugins que devolvem zero.

## O que o host de hoje é

O host em processo é o caminho de menor latência e o único que existe. Um scan noutro processo, como o prompt separa, não protege a reprodução: um plugin que bloqueia ou cai durante o som continua no processo que o está a tocar. `try`/`catch` de C++ não apanha uma violação de acesso.

Enquanto o isolamento não estiver medido, o relatório diz a limitação e há um modo sem plugins de terceiros. Não se chama ao produto à prova de crash.

### Decisão: adoptar

Manter o `PluginHostController` como host em processo, com esse nome visível. Não o apresentar como sandbox.

## Isolamento para palco

O modo isolado, quando existir, é um processo por cadeia de um bus, não um processo único para todos os plugins. Assim, a queda de um efeito de um bus não cala os outros buses nem o motor. Um processo para todos só poupa memória e, se cair, leva todas as cadeias que lá estavam.

O áudio atravessa filas reservadas antes do callback. O watchdog que vê se o processo responde não corre na thread de áudio. Se o processo morre ou deixa de responder, a política por omissão é silenciar esse bus com uma transição curta. Bypass automático de um limiter não é a omissão: só se o operador tiver escolhido essa política para aquele bus. Em Espetáculo não se troca a cadeia a meio do som.

A latência anunciada é a soma do que o plugin declara com o atraso fixo da IPC, medido, em amostras. Os outros caminhos até ao mesmo ponto de soma atrasam-se por essa soma. Um valor que muda não realoca memória dentro do callback. Se o plugin declara zero e o som chega tarde, mostra-se a latência medida da cadeia, não se inventa compensação.

### Decisão: adaptar

O isolamento por bus adopta a ideia do processo separado, no corte de um processo por cadeia e não no de todos juntos. Rejeitar tratar o scanner como protecção de palco. Rejeitar recuperar o crash com `try`/`catch`. Rejeitar chamar isolado a um host que ainda corre no processo do GO.

## Encaminhamento

Backend: o host actual permanece em processo e identificado assim. O modo isolado, em M4, é um processo por bus, com filas de áudio reservadas, latência declarada mais a da IPC, e watchdog fora do callback. Na falha, o bus silencia; não se faz bypass de um limiter por omissão. O scan separado não conta como isolamento.
Frontend: mostrar «em processo» ou «isolado» por bus, a latência acumulada em amostras, e o modo sem plugins de terceiros enquanto o isolamento não estiver testado. Em Espetáculo não há troca de cadeia.
Tester: um plugin de prova que cai no processo do CueDeck derruba o áudio; o mesmo plugin no processo do bus cala só esse bus e o GO dos outros continua. Medir o atraso extra da IPC e confirmar que entra na compensação. `getLatencySamples` antes de preparar o plugin não chega como número final.
Evaluator: confirmar que não se chamou sandbox ao `PluginHostController`, que `try`/`catch` não foi a protecção, e que o produto não foi descrito como à prova de crash.

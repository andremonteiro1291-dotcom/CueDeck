# Práticas de escala de vozes e masters

Data: 2026-11-12

Consulta para passar de 16 vozes ao alvo de 128 vozes estéreo e 32 masters. Este texto não altera código. O motor de hoje tem `kMaxVoices = 16`. A meta está em `docs/architecture.md` e no prompt: 48 kHz, buffer 256, num PC de referência identificado, com perfis publicados. Não é uma garantia para qualquer máquina nem para 128 cadeias de plugins.

256 amostras a 48 kHz são 5,33 ms. Cada bloco tem de ficar pronto dentro desse prazo, sempre, não em média. Ross Bencina formula a regra: se não se sabe quanto tempo leva, não se faz no callback. Não alocar, não fechar um mutex, não ler disco, e preferir o pior caso a um algoritmo rápido quase sempre. Página: [Real-time audio programming 101](http://www.rossbencina.com/code/real-time-audio-programming-101-time-waits-for-nothing).

`AudioDeviceManager::getCpuUsage` devolve a proporção média de CPU dentro dos callbacks, entre 0 e 1. Não é o pior bloco. Página: [juce::AudioDeviceManager](https://docs.juce.com/master/classjuce_1_1AudioDeviceManager.html).

## Pool de vozes

O `Synthesiser` do JUCE recebe as vozes por `addVoice` antes de tocar. O número de vozes é a polifonia. Roubar uma nota já a tocar só acontece se `setNoteStealingEnabled` estiver ligado. Página: [juce::Synthesiser](https://docs.juce.com/master/classjuce_1_1Synthesiser.html). O caminho que escolhe a vítima ordena uma lista; há relatos de que esse caminho aloca e fecha um lock dentro de `processBlock`. Página: [Allocation and locks in findVoiceToSteal](https://forum.juce.com/t/allocation-and-locks-in-synthesiser-findvoicetosteal/52307).

### Decisão: adaptar

O pool do CueDeck fica reservado antes do callback: 16 enquanto essa for a medida feita; 128 só depois do perfil. A voz nova que não cabe é recusada, com erro visível, como a polifonia esgotada já faz. Não se rouba uma cue de palco. Não se adopta o `Synthesiser` como motor do espectáculo.

Achar uma voz livre tem de ter um tecto conhecido. Uma lista livre, preenchida fora do callback, é o bastante. Percorrer 128 entradas fixas também, se o tempo máximo couber no bloco. Crescer o array dentro do callback não.

## Custo da matriz

Cada voz pode ir a vários masters, e cada master a canais. O pior caso não é «32 faders no ecrã»: o prompt manda o mixer fazer scroll e não desenhar os 32 de uma vez. O custo de áudio é outro. 128 vozes, cada uma somada a 32 masters, em todas as amostras do bloco, é o caso a medir à parte. Um espectáculo em que cada cue tem um ou dois envios é outro número.

Os ganhos da matriz calculam-se fora do callback, numa tabela fixa. O callback só lê essa tabela e soma. Um envio em silêncio não se percorre. Comparar textos de `busId` amostra a amostra não escala.

### Decisão: adaptar

Medir duas matrizes: todos os envios ligados, e o padrão de um ou dois envios por voz. Publicar as duas. Não usar o desenho dos faders como prova de que a soma cabe no bloco.

## O que publicar antes de afirmar

Um render offline de 128 vozes prova a conta e o ficheiro. Não prova que o callback de um dispositivo real acaba a tempo.

Antes de escrever que o alvo se cumpre, o relatório em `docs/PROGRESS.md` tem de trazer, no mesmo PC:

- máquina, Windows, backend, driver e dispositivo;
- 48 kHz e buffer 256, e também 128 e 512 quando o dispositivo os aceitar;
- 128 vozes estéreo e 32 masters, com o número de envios por voz;
- tempo máximo do callback e um percentil alto, ao lado da média de `getCpuUsage`;
- falhas do dispositivo ou blocos perdidos, durante um ensaio contínuo de 4 horas sem plugins;
- memória e leituras de disco;
- um segundo perfil, à parte, com os plugins nomeados, e outro com LTC e gravação.

Plugins pesados em 128 vozes não cabem na frase do perfil sem plugins. A frase vale só para o PC e o perfil medidos.

### Decisão: adoptar

A meta adopta-se como medição, não como promessa. Rejeitar declarar 128/32 porque a média de CPU ficou baixa, ou porque o teste offline passou.

## Encaminhamento

Backend: pool fixo, reservado antes do callback; a voz que não cabe é recusada e não rouba outra. Ganhos da matriz numa tabela pronta. O callback não aloca, não cresce o pool e não percorre envios mudos. 16 permanece o tecto até haver perfil.
Tester: medir 128×32 no pior caso de envios e num caso de um ou dois envios, a 48 kHz e buffer 256, com o tempo máximo do bloco e não só `getCpuUsage`. Quatro horas sem plugins, e um perfil separado com plugins nomeados. Offline não substitui o dispositivo.
Evaluator: confirmar que o relatório nomeia o PC, o driver e os xruns, e que 128 vozes com plugins não foram apresentadas como o perfil sem plugins.

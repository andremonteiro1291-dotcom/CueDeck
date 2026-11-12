# Práticas ASRC entre interfaces

Data: 2026-11-12

Consulta para ligar a saída PA (relógio A) a uma saída secundária (relógio B) sem fingir word clock comum. Este texto não altera o motor ainda. O requisito está na secção 11 e no marco M2 do prompt.

## O problema

Dois `AudioIODevice` com osciladores independentes não mantêm a mesma taxa exacta. Mesmo ambos a «48 kHz», a deriva em ppm enche ou esvazia o FIFO entre o produtor (callback PA) e o consumidor (callback secundário). Sem correcção há underflow (silêncio/glitch) ou overflow (cortes).

Fontes primárias usadas nesta noite:

- Controlo por ocupação do buffer circular (AOD) com P/PI sobre o valor de deriva ASRC — [NXP AN14693](https://docs.nxp.com/bundle/AN14693/page/topics/asrc_drifting_calculation_p_control_and_pi_control.html).
- ASRC + ajuste de deriva em samples/s — [Infineon ASRC README](https://github.com/Infineon/audio-voice-core/blob/master/docs/ASRC-README.md).
- FIFO assíncrono com PID a mirar meio-cheio, com trade-off latência vs distorção — [XMOS Asynchronous FIFO](https://www.xmos.com/documentation/XM-010383-UG/html/doc/rst/asynchronous_fifo/asynchronous_fifo.html).
- Regra geral de tempo real: se não se sabe quanto tempo leva, não se faz no callback — [Ross Bencina](http://www.rossbencina.com/code/real-time-audio-programming-101-time-waits-for-nothing).

## Decisões

### Adoptar

- Estimar deriva pela ocupação suavizada do FIFO secundário (alvo: meio-cheio).
- Limitar a correcção (ppm / samples por bloco) para não audibilizar um salto brusco.
- Política explícita de underflow (inserir silêncio ou repetir amostra com contador) e overflow (descartar com contador), visível no diagnóstico — sem «recuperar» em silêncio.
- Trabalho pesado de interpolação com custo limitado e previsível por bloco; sem alocar no callback.

### Adaptar

- Não adoptar PLL de hardware nem feedback USB ASYNC: o CueDeck corre em WASAPI/ASIO de utilizador, sem controlo do oscilador da placa.
- Implementado: laço P por ocupação + `AsrcLinearResampler` (≤2 frames/bloco). Linear não é qualidade de produção; medir com duas placas antes de afirmar.
- Próximo passo de qualidade: interpolador de ordem superior ou libraria ASRC com deriva em samples/s, ainda com teto por bloco.

### Rejeitar

- Afirmar que duas saídas JUCE estão sincronizadas à amostra sem ASRC ou word clock.
- Seek/reposition de cues como forma de «corrigir» deriva entre interfaces.
- Subir o FIFO sem limite «para caber a deriva» sem publicar a latência resultante.

## Encaminhamento

Backend: classe de ponte PA→secundária com FIFO, ocupação, limites de correcção e contadores; resampler determinístico no caminho secundário; sem tocar no callback do PA além de escrever no FIFO.
Tester: ensaio longo com duas placas reais; registar underflow/overflow e latência média; fixture sintética com deriva injectada.
Evaluator: confirmar que a UI não diz «sincronizado à amostra» enquanto o ASRC adaptativo não estiver ligado e medido.

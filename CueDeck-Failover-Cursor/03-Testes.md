# CueDeck Failover | Ensaio de aceitação

Usar uma cópia do espetáculo, sem público. Começar com PA, monitores e comandos externos isolados. Registar data, operador, versão e revisão, interfaces, drivers, taxas, buffers, plugins, switch, canais da mesa e resultados. Todos os ensaios abaixo estão pendentes até à implementação.

## Preparação física

1. A e B por Ethernet. Cada PC com a sua cópia local de todos os ficheiros. Confirmar que desligar A não retira o acesso de B a disco, rede ou interface.
2. Exemplo para um master estéreo numa WING. A em dois canais ligados em estéreo e B noutros dois. Verificar patch e ganho, alinhar tratamento e compensação de delay. Rotular claramente A e B. Para N masters repetir em cada destino.
3. Isolar B de todas as saídas para público e palco. Conferir envios pré-fader, matrizes, efeitos, gravação e stream. Confirmar PFL de B em auscultadores. Não confiar apenas no fader da frente. Verificar que o caminho de escuta continua disponível na configuração de mute usada.
4. Testar com impulsos a nível baixo gravados em pistas independentes de um único gravador multicanal. Medir a distância entre impulsos em amostras × 1000 / taxa de gravação. Exemplo, 48 amostras a 48 kHz equivalem a 1 ms. Compensar diferenças dos caminhos de medição. Nunca somar A e B ao PA para fazer o teste.

## Matriz de aceitação

| Ensaio | Resultado exigido |
|---|---|
| Mesmo nome e número de cues, WAV diferente | B bloqueado e identificação da cue |
| Caminho diferente e bytes idênticos | Conteúdo reconhecido, validar patch local |
| Plugin obrigatório ausente ou áudio fechado | Sem indicação de pronto |
| Buffer 128 em A e 256 em B | Medir saída, sem presumir alinhamento |
| GO por teclado, web, MIDI, rato e timecode | Mesma instância e destino, uma única execução |
| GO inválido com música a tocar | Áudio anterior preservado, sem disparo em B |
| 12 vozes, pad repetido, loop e pausa seletiva | IDs distintos, posições e retoma coerentes |
| Fade de 5 s e perda de rede aos 2 s | Curva já aceite termina localmente |
| Atrasar ACK, duplicar evento, saltar sequência | Sem GO repetido, lacuna sinalizada |
| Desligar cabo mantendo A operacional | Nenhuma promoção, áudio continua, métricas invalidadas |
| Parar motor em A mantendo heartbeat | Alerta de motor independente da ligação |
| Terminar A a meio de música | B continua, passagem manual sem voltar ao início |
| Assumir B sem rede | Próximo GO correto, comandos externos bloqueados até confirmação |
| Religar A desatualizado | A regressa como reserva após validação, sem replay ou promoção |
| PANIC com GO agendado | Cancelar pendentes, exigir rearme, sinalizar par sem confirmação |
| Encerrar com socket bloqueado e dados incompletos | Sem bloqueio da UI nem callback após destruição |
| Par não autorizado, certificado alterado ou versão incompatível | Recusar controlo e indicar motivo |
| Duas horas de reprodução com 100 disparos | Registar falhas, desvios, CPU, memória, reconexões e eventos perdidos |

## Registo e decisão

Medir no início, aos 10, 30, 60 e 120 minutos e após reconexão. Repetir com plugins, sem plugins e com a carga máxima do espetáculo. Comparar estimativa do software e gravação física. Anotar mediana, percentil 95, máximo, diferença ao longo do tempo, tempo de alerta e tempo de passagem manual. Guardar logs A/B e gravações.

| Teste | Desvio medido | Incidentes | Passou / falhou | Evidência |
|---|---|---|---|---|
| | | | | |

Não aprovar se houve GO duplicado, reprodução incorreta, abertura automática, perda de controlo local, falsa indicação de prontidão ou retorno indevido. Definir tolerância de alinhamento para o espetáculo com o operador. A comutação manual pode introduzir uma pausa audível mesmo com ambos os leitores alinhados.

## Casos adicionais obrigatórios da versão Failover

Para cada caso registar versão, reprodução, resultado esperado e observado, logs e veredicto. Estado inicial de todos os casos — pendente.

| Caso | Injeção | Aceitação |
|---|---|---|
| F01 | B invisível, depois ativado, multicast indisponível | Só B disponível é descoberto. IP manual funciona |
| F02 | PIN errado, expirado e reutilizado | Rejeitar, limitar tentativas, revogar e emparelhar novamente |
| F03 | Versões diferentes | Aceitar se compatíveis e mostrar motivo exato se incompatíveis |
| F04 | Projeto vazio, 100 músicas depois, sem Guardar | B segue ordem, edições, undo/redo e prioridade após mudança de standby |
| F05 | Projeto pronto com áudios de dois discos, pads e nomes repetidos | Guardar B, desligar rede, reabrir como projeto normal, verificar ficheiros e automações |
| F06 | Cópia interrompida a 74%, reinício, disco cheio | Progresso visível nos dois, retoma parcial, A toca, preservar última cópia íntegra |
| F07 | VST ausente e opcional, depois obrigatório | Aviso informativo no primeiro e bloqueio no segundo |
| F08 | Rato, tecla, painel web e alteração de routing no backup | Só saídas físicas editáveis e monitorização permitida |
| F09 | A falha aos 40 s de uma sequência | Fade aos 45 s e próxima cue aos 60 s exatamente uma vez |
| F10 | A e B confirmam alerta simultaneamente | Uma decisão e uma transação. Nunca duas promoções |
| F11 | Processo de A termina e Watchdog permanece | Em automático, B pronto assume após prova. Nos outros modos aguarda operador |
| F12 | Perda total da máquina A ou rede sem prova | Não promover sozinho, permitir operação manual depois de verificar isolamento |
| F13 | B assume, edita e A regressa | B mantém controlo, A copia apenas diferenças, notificação após validação |
| F14 | Desvios de −500, +499 e +500 ms, relógio inválido | Crítico, atenção, crítico e desconhecido respetivamente |
| F15 | Fecho normal, cancelamento, ACK perdido e guardar falha | Sem falsa promoção, sem confirmação inventada ou perda da última versão válida |
| F16 | Teste simulado em espetáculo e exportação de logs | Impedir simulação em direto, validar logs de ambos sem segredos |
| F17 | Perda de rede durante cedência e reinício de ambos | Nunca aceitar duas autoridades por recuperação automática. Exigir reconciliação em conflito |
| F18 | Fechar ambos e abrir um projeto diferente | Sessão anterior não reativa. Ficheiros antigos disponíveis até limpeza manual |

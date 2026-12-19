# CueDeck — prompt mestre de desenvolvimento para Cursor IA

Versão 2 • 12 novembro 2026 • Especificação consolidada após perguntas interativas

Nome definitivo: CueDeck. Aplicação gratuita e open source.
Decisões confirmadas: teatro/eventos e música ao vivo; várias interfaces simultâneas; VST3 de efeitos em masters e pistas; editor básico completo não destrutivo; cues, pads e timeline; LTC/MTC IN/OUT; MIDI de controlo e sincronização; gravação apenas de masters; um monitor e toque como configuração principal, com layout configurável; meta de 128 vozes e 32 masters. Hardware ainda por definir. Investigar fontes abertas na internet/GitHub e usar REA quando houver uma questão concreta que o justifique.

## INÍCIO DO PROMPT — copiar daqui até FIM DO PROMPT

Atua como engenheiro sénior de software de áudio em tempo real, arquiteto C++ para Windows, especialista em hosts VST3 e designer de ferramentas de operação de espetáculos. Desenvolve uma aplicação desktop nativa Windows x64 chamada CueDeck. Quero código funcional, compilável e testado; uma interface ilustrativa ou um conjunto de botões sem implementação não satisfaz o pedido.

O produto serve técnicos de som em teatro, eventos e música ao vivo. Deve disparar ficheiros de áudio manualmente, em simultâneo, em sequências e como grupos de stems sincronizados. Deve ter vários masters independentes, volume e plugins VST3 por master, e permitir escolher nas configurações dispositivos e canais físicos de saída. Várias interfaces de áudio simultâneas são um requisito do produto final, não uma opção a eliminar silenciosamente.

Trabalha por fases verificáveis. Primeiro inspeciona o repositório e ferramentas instaladas, consulta documentação oficial atual e propõe uma arquitetura curta. Depois implementa a primeira fase e continua pelas seguintes conforme a capacidade do ambiente. Mantém um registo de progresso persistente. Não marques funções como completas sem prova. Se não conseguires executar um teste de hardware, deixa-o explicitamente pendente. Faz perguntas apenas quando uma decisão bloqueante não possa ser resolvida com os requisitos abaixo.

### 1. Plataforma e base técnica

- Windows 11 x64 como plataforma principal; avaliar Windows 10 x64 como compatibilidade adicional a testar.
- C++20, JUCE estável e CMake, compilação MSVC/Visual Studio Build Tools. Fixar versões/tags/commits exatos; não depender de branches flutuantes.
- Aplicação standalone .exe com funcionamento offline sem conta. Motor JUCE; UI nativa desacoplada. Prototipar JUCE com docking próprio versus Qt 6 Widgets com QDockWidget e motor JUCE antes de escolher. Medir risco de integração de event loops, foco, HiDPI, toque e editores VST. Escolher uma única stack de UI num ADR. Não adicionar Qt e JUCE como dois frameworks de UI concorrentes sem integração comprovada. Evitar browser, servidor ou Python como requisito do produto final.
- Suportar ASIO, WASAPI partilhado/exclusivo e DirectSound; investigar MME/WaveOut e WDM-KS como backends opcionais se houver implementação e testes reais. Configurar explicitamente módulos/flags. Não assumir que ativar JUCE abre várias interfaces automaticamente. Ver secção 17 para matriz de compatibilidade.
- CMakePresets, Debug/Release e testes executáveis pelo CTest. Documentar ferramentas necessárias e comandos reais.
- Verificar e documentar licenças das versões efetivamente utilizadas de JUCE, ASIO, SDK VST3, codecs e bibliotecas de resampling/time-stretch. Não assumir que todas são gratuitas para qualquer distribuição.
- VST3 Windows 64 bits. VST2, plugins 32 bits, AU e AAX fora do âmbito inicial; indicar formatos incompatíveis com mensagens claras.
- Interface e ajuda em português de Portugal, com infraestrutura de tradução; nomes de classes e código em inglês.

### 2. Modelo de produto e modos de utilização

Um projeto representa um espetáculo e contém biblioteca de media, listas de cues, páginas de pads, grupos de stems, buses/masters, routing lógico, automações e configurações de controlo.

Separar três conceitos: definição de cue, instância de reprodução e posição de seleção/GO. Selecionar uma cue não a reproduz. Alterar a seleção não interrompe uma cue ativa. Pode haver múltiplas instâncias do mesmo ficheiro.

Modos:
1. Preparação: edição de cues, routing, plugins, ficheiros e sequência.
2. Espetáculo: controlos essenciais grandes, edição estrutural bloqueada, avisos não modais e GO sempre acessível.
3. Ensaio: começar de uma cue ou posição, testar transições e saltar secções sem alterar a programação original.

Vistas: Cues, Pads, Timeline, Editor, Mixer, Routing, Timecode, MIDI, Gravação e Configurações. Cues e pads partilham o mesmo motor e podem tocar ao mesmo tempo. O operador pode escolher quais as secções visíveis e guardar layouts.

### 3. Tipos de cue e comportamento preciso

Implementar Audio, Group, Wait, Fade, Stop, Pause, Resume, Playlist e Marker/Note. MIDI Send, OSC Send, Timecode e Recall de snapshots também são requisitos da versão completa, entregues em fases explícitas. Cada cue tem UUID estável, número visível editável, nome, notas, cor, estado e indicação de erros.

Audio:
- Play, pause, resume, stop; posição inicial/final não destrutiva, ganho, pan/balance e routing.
- Fade-in/out configuráveis, curvas linear/equal-power e envelopes editáveis.
- Loop por região, número finito de repetições ou infinito, e comando para sair do loop no fim da região atual.
- Retrigger configurável: ignorar se ativa, reiniciar, alternar start/stop ou sobrepor nova instância. Limite explícito de polifonia e política quando atingido.
- Duração e tempo restante; distinguir duração de media, loops e cauda de efeitos.
- Fade de paragem por defeito; paragem imediata num comando distinto.

Grupos:
- Paralelo: todos os membros prontos começam no mesmo índice de amostra do motor.
- Sequencial: respeitar as transições definidas.
- Stems: cursor e transporte comuns; pause, seek, loop e resume atómicos para todos os stems. Click/guia seguem routing separado.
- Política explícita se faltar um membro: por defeito bloquear o arranque do grupo crítico e mostrar a causa. Não arrancar parcialmente sem opção declarada.

Transições:
- Manual: aguardar GO.
- Auto-continue: acionar a próxima cue após atraso contado desde o início da cue atual.
- Auto-follow: acionar a próxima após o fim da cue atual mais atraso configurado.
- Definir se “fim” considera fim do ficheiro ou cauda dos efeitos, por opção explícita.
- Validador deteta ciclos e loops infinitos não intencionais. Loops intencionais exigem marcação própria.
- Cancelar cue/grupo invalida eventos futuros associados através de IDs de geração; nunca deixar um auto-follow antigo disparar depois de STOP.

Fade cue atua sobre instâncias ou buses identificados explicitamente. Não confundir fade do nível da instância atual com alteração permanente do volume da definição da cue. Definir precedência: nova automação substitui a anterior no mesmo parâmetro; intervenção manual assume controlo e indica automação suspensa.

GO deve disparar apenas uma vez por pressão, sem repetição automática do teclado. Atalhos não atuam enquanto se escreve num campo. Determinar e testar o comportamento de foco quando uma janela VST está aberta. GO avança a seleção segundo regra documentada, sem parar outras cues. Duplo clique nunca dispara som por defeito.

### 4. Media e biblioteca

- Primeira entrega: WAV PCM/float, AIFF, FLAC, MP3 e Ogg Vorbis, de acordo com os decoders realmente presentes.
- Fase de formatos alargados: M4A/AAC, WMA e Opus através de backend apropriado, validado e documentado. Não anunciar formatos só pela extensão.
- Para formatos comprimidos e arranque preciso, permitir pré-conversão offline para cache PCM à sample rate do projeto. Converter fora da thread de áudio, sem substituir o original.
- Ficheiros mono, estéreo e multicanal, 44,1/48/88,2/96 kHz e profundidades suportadas pelo decoder; resampling explícito quando necessário.
- Matriz por canal para áudio multicanal; não fazer downmix implícito nem assumir layout de canais sem metadados/atribuição do utilizador.
- Arrastar ficheiros e pastas, importação múltipla, ordenação natural, tags, procura, metadados, indicação de formato, canais e duração.
- Waveform gerada em background com cache, zoom, marcadores e seleção de região.
- Pré-carregar início das cues e streaming com buffers para ficheiros longos; orçamento de memória configurável. Não carregar toda a biblioteca em RAM.
- Normalização não destrutiva opcional, análise de peak/loudness em background e indicação do ganho aplicado; nunca normalizar automaticamente ficheiros importados.
- Paths Unicode, relativos ao projeto quando possível; relink de ficheiros em falta por procura assistida e hash. Erros não podem bloquear o áudio já em reprodução.
- Ficheiros DRM ou inválidos devem ser rejeitados com explicação. Não alterar os originais.

### 5. Motor, buses e masters

Modelo: fonte/clip -> efeitos da instância/pista -> ganho/envelope e matriz de canais -> bus lógico -> inserts pre-fader -> fader/mute -> inserts post-fader -> medição final -> matriz de saída -> dispositivo/canais físicos.

Permitir múltiplos buses masters mono/estéreo e expansão multicanal. Exemplos: PA, Palco, Click, Broadcast e Preview. Não obrigar todos a passar por um único master estéreo final. Os nomes são editáveis. Uma cue pode alimentar vários buses com ganhos de envio independentes; definir sends pre/post-fader de forma inequívoca.

Cada bus tem:
- Fader em dB de -infinito até +12 dB, unidade em 0 dB, entrada numérica, mute suavizado e medição pre/post.
- Peak, RMS, clip latch e reset. Só chamar true peak a uma medição que implemente oversampling adequado.
- Inserts VST3 ordenáveis pre/post-fader, bypass individual/global, estado e latência.
- Delay de alinhamento e polaridade por canal.
- EQ, compressor e limiter opcionais implementados ou integrados com DSP verificável; nada de controlos fictícios. Limiter final pós-fader se ativado; indicar a latência.
- Solo seguro para pré-escuta (PFL/AFL) por defeito. Solo-in-place no PA deve ser modo explícito e claramente assinalado.

Preview é um bus dedicado, nunca enviado automaticamente ao PA. Click e guia também nunca são adicionados ao PA por fallback. O controlo global de nível é um grupo de ganho/DCA opcional que afeta apenas os buses escolhidos. Disponibilizar Mute All/Stop All independentes de qualquer DCA.

Routing lógico em matriz com origem, destino, ganho e rótulos. Validar feedback/ciclos e bloqueá-los. Se dois buses convergirem no mesmo canal físico, somar explicitamente e mostrar possível aumento de nível; garantir um único escritor por buffer físico.

### 6. Várias interfaces em simultâneo — requisito essencial

Separar o grafo de áudio lógico da camada de dispositivos. Investigar primeiro um protótipo de duas saídas físicas, antes de investir na UI completa.

1. Modo com relógio comum: uma interface multicanal ou dispositivos sincronizados e expostos por driver compatível. Fornecer alinhamento ao nível de amostra quando o hardware/driver o permita.
2. Modo multi-interface independente: vários endpoints WASAPI e, quando tecnicamente comprovado, combinação com ASIO. Não prometer abertura simultânea de vários drivers ASIO nem assumir suporte universal; testar cada combinação e expor uma matriz de compatibilidade.

Renderizar o grafo uma única vez por intervalo do relógio do motor. Não executar o mesmo motor separadamente em cada callback de dispositivo, porque isso duplicaria avanço, cues e automações. Cada endpoint consome o seu FIFO de saída com buffers pré-alocados. Documentar quem é produtor e consumidor e o relógio de referência.

Usar ASRC/resampling adaptativo nos endpoints com relógios independentes, estimativa suavizada de deriva por ocupação dos buffers/timestamps, limites de correção e política de underflow/overflow. Diferentes sample rates e buffers exigem adaptação explícita. O trabalho no callback deve ser limitado e previsível.

Disponibilizar calibração de delay por dispositivo, buffer alvo, latência declarada e estimada, offset manual, estado de sincronização e contadores de falhas. Não confundir correção de deriva com sincronização física sample-accurate. Para stems críticos distribuídos por interfaces independentes, mostrar a limitação e oferecer teste de alinhamento; não garantir coerência de fase absoluta.

Configurações de cada dispositivo: backend, identificador persistente, nome, canais ativos, mapeamento mono/estéreo, sample rate, buffers suportados e painel ASIO quando disponível. Não identificar dispositivos apenas pela ordem da enumeração ou por nome potencialmente duplicado.

Abrir configuração nova numa transação validada; manter configuração anterior se falhar. Mudanças que reiniciam hardware ficam bloqueadas em Espetáculo ou requerem ação explícita de sair desse modo.

Perda de dispositivo: silenciar apenas o endpoint afetado, manter os restantes quando tecnicamente possível, sinalizar erro, preservar routing e nunca escolher automaticamente os altifalantes do portátil. Se cair o relógio principal, usar uma política pré-definida e testada para transporte: parar todos ou continuar com referência interna; mostrar qual ocorreu. Reconexão exige rearme explícito para não voltar a lançar áudio inesperado.

### 7. Hosting VST3 em pistas/cues, buses e masters

- Scanner num processo separado com timeout por plugin, cache, blacklist/quarentena e opção de repetir scan. Procurar diretórios VST3 padrão e pastas adicionais configuradas.
- Hosting real: validar bus layout mono/estéreo/multicanal, sample rate, block size, prepare/process/release e automação suportada. Não aceitar layout incompatível silenciosamente.
- Editor nativo e editor genérico de parâmetros, HiDPI, presets e estado binário por instância guardado no projeto. Guardar identificador de fabricante/plugin e versão; ficheiro ausente mantém slot e estado para restauro.
- Bypass, reorder e remoção preparados fora do callback; swap seguro do grafo e crossfade quando necessário. Estado de plugins obtido fora da thread de áudio.
- Plugin delay compensation por caminho e ponto de soma, incluindo dry/wet, retornos e buses convergentes. Mostrar latência acumulada e gerir alterações de latência sem realocação no callback. Mudanças estruturais potencialmente disruptivas ficam bloqueadas em espetáculo.
- Tail handling com limite configurável; não cortar reverberação inadvertidamente. STOP normal e PANIC têm semânticas diferentes.
- CPU por plugin apenas se instrumentação for suficientemente leve; não inventar precisão.
- Distinguir proteção no scan de proteção em runtime: scanner separado NÃO protege a reprodução de um plugin que bloqueia/crasha.
- Primeiro host em processo, explicitamente identificado como tal. Antes de declarar edição robusta para palco, implementar e testar modo isolado em processo por cadeia/bus com IPC de áudio prealocado, latência conhecida, watchdog fora da thread RT e política de crash. Não tentar recuperar access violations de plugins com simples try/catch C++.
- Se isolamento não estiver concluído, declarar a limitação no relatório e disponibilizar modo sem plugins terceiros. Não chamar o produto crash-proof.
- Em falha isolada, política por bus: silenciar ou bypass com transição; por defeito silenciar um bus que dependa de processamento de proteção. Nunca contornar um limiter sem o operador ter escolhido essa política.

### 8. Arquitetura em tempo real

- Callback de áudio sem alocações, locks bloqueantes, I/O de ficheiros/rede, logs síncronos, scan, carregamento de plugins ou atualizações de UI.
- Preparar buffers, leitores, resamplers e grafo fora da thread RT. Recolher recursos antigos fora dessa thread, incluindo destrutores.
- Filas de comandos com capacidade fixa e política explícita para overflow. PANIC tem mecanismo independente para nunca ficar preso atrás de uma fila cheia.
- Audio sample counter como referência de agendamento; dividir blocos em offsets de eventos para disparo preciso. Timers da UI não são o relógio musical.
- Para MIDI/OSC externos, timestamp e jitter documentados; não prometer precisão sample-accurate de uma mensagem que chega por rede.
- Snapshot de estado para UI sem bloquear áudio. Atualizar medidores a cerca de 30 Hz, com opção reduzida. Waveform, pesquisa e saving em workers.
- Floating point interno, gain smoothing, prevenção de denormals, validação NaN/Inf em fronteiras relevantes e controlo explícito de clipping na saída.
- Parâmetros DSP modificados por comandos RT-safe. Nós de grafo referenciados por IDs estáveis.
- Estado: Stopped, Preparing, Ready, Playing, Paused, FadingOut, Completed, Error. Documentar transições e estados possíveis para grupos.

### 9. Música ao vivo e controlo externo

- Stems com arranque e transporte comuns, click dedicado, count-in, BPM e assinatura de compasso.
- Primeiro, reprodução à velocidade original; depois time-stretch/pitch com biblioteca avaliada quanto a qualidade, latência e licença. Não implementar alteração de pitch apenas mudando sample rate e chamar-lhe time-stretch independente.
- Marcadores de música, setlists, próxima música preparada, modo quantizado opcional com relógio comum. Mudança de tempo só quando implementada e testada.
- Atalhos editáveis, MIDI Learn para note/CC, escolha de dispositivo/canal, feedback MIDI quando suportado.
- OSC local/remoto opcional: namespace documentado, estado/feedback e controlo de acesso à rede. Desativado por defeito fora de localhost; evitar depender da internet.
- Integração Stream Deck via atalhos ou OSC documentado; módulo Companion dedicado é expansão, não promessa de integração já existente.
- MIDI Clock/MTC/LTC de entrada e saída são requisitos obrigatórios, detalhados nas secções 18–19; não são funcionalidades apenas futuras. Reprodução de ficheiros .mid e instrumentos VSTi ficam fora do âmbito escolhido. Não confundir MIDI Clock, MTC, LTC e word clock.
- Ducking opcional de buses por trigger/cue, attack/release e profundidade. A captura áudio inicial destina-se a LTC; não incluir gravação de microfones nem processamento live input sem novo requisito.

### 10. Segurança operacional e persistência

- Stop All com fade configurável; PANIC imediato corta saídas, cancela agendamentos e caudas, sem diálogos de confirmação.
- PANIC mantém um latch de silêncio até rearme explícito; rearme não reinicia cues anteriores. Testar que caudas de plugins não regressam depois do rearme.
- Modo espetáculo bloqueia apagar cues, substituir ficheiros e alterar grafo/dispositivos. Faders e controlos de transporte continuam disponíveis.
- Preflight: ficheiros, decoders, plugins, saídas, canais, routing de click/preview, cache/preload, espaço em disco e compatibilidade do projeto. Distinguir aviso de erro bloqueante.
- Guardar por escrita temporária e substituição atómica, backups rotativos, autosave em background e recuperação após crash. Undo/redo para edição, sem reverter efeitos físicos de uma cue já disparada.
- Formato versionado: manifest JSON com schemaVersion e UUIDs; pasta/pacote com media opcional, presets/estados VST e caches descartáveis. Migrações testadas e proteção contra path traversal na importação.
- Separar routing lógico do projeto de perfis de hardware por máquina; abrir um projeto noutro computador não deve aplicar saídas perigosas automaticamente.
- Exportar pacote portátil com todos os media escolhidos e relatório do que ficou externo. Não redistribuir os binários de plugins terceiros.
- Logs assíncronos, crash reports locais e exportação de diagnóstico; sem telemetria obrigatória.
- Reabertura após falha sempre parada; nunca retomar som automaticamente.
- Impedir suspensão enquanto a sessão de espetáculo estiver ativa com API apropriada, sem modificar globalmente o sistema.

### 11. Design visual e interação

Visual profissional de consola/software de áudio: sóbrio, legível, denso mas organizado. Sem glassmorphism, grandes gradientes, brilho neon, decoração 3D ou medidores fictícios.

Tokens: fundo #11151B, painéis #1B222C, superfícies #252E3A, bordas #354152, texto #EEF2F6, secundário #A9B5C4. Ciano #39BFD0 para seleção; verde #54C78A para reprodução; âmbar #E6B45D para avisos; vermelho #E36969 para erro e paragem. Cor sempre acompanhada de texto/ícone.

Tipografia Segoe UI; números tabulares para durações e dB. Base 14–15 px a 100%, fontes e controlos maiores no modo espetáculo. HiDPI 100/125/150/200%, teclado acessível e contraste legível a distância. Layout principal pensado para um monitor tátil, 1920x1080, adaptável a 1366x768 e ecrãs maiores, com painéis acopláveis, ocultáveis, redimensionáveis e destacáveis. Ver secção 21 para comportamento explícito.

Ecrã principal:
- Topo: nome do espetáculo, estado guardado, modo, motor/clock, sample rate, buffers e diagnóstico discreto.
- Esquerda: listas de cues, setlists e biblioteca pesquisável.
- Centro: tabela de cues com número, estado, nome, duração, restante, saída e modo de transição. Cue pronta e cue ativa visualmente distintas; várias linhas podem estar em reprodução.
- Direita: inspector da cue selecionada, waveform, início/fim, fades, loop e sends.
- Zona inferior: mixer recolhível com masters PA, Palco, Click, Broadcast e Preview, inserts, faders, medidores reais e destino físico sempre legível. Scroll para mais buses.
- Transporte fixo: GO grande, cue seguinte e tempo restante, Pause, Stop com fade e PANIC separado. O botão GO não desaparece ao trocar de vista.
- Vista Pads: grelha configurável com nome, duração, progresso, atalho e estado; páginas e grupos de exclusão opcionais.
- Routing: matriz editável e lista de dispositivos/estado, sem cabos decorativos ilegíveis.
- Configurações: Áudio/Dispositivos, Masters e Routing, Plugins, Atalhos/MIDI/OSC, Projeto, Aparência e Diagnóstico.

O mockup anterior com outro nome é apenas referência conceptual: todo o produto deve identificar-se como CueDeck. Não constitui prova de funções implementadas. Não copiar logótipos nem interface exata de programas existentes. Centralizar nome e identidade em configuração para renomear facilmente.

### 12. Organização sugerida

src/app, src/audio, src/devices, src/routing, src/cues, src/media, src/plugins, src/persistence, src/control, src/ui, src/diagnostics; apps/plugin_scanner e apps/plugin_worker; tests/unit, tests/integration, tests/audio e tests/hardware; docs e assets.

Serviços/componentes: AudioEngine, CueScheduler, PlaybackVoice, StemGroup, BusGraph, RoutingMatrix, DeviceEndpoint, ClockCoordinator, AdaptiveResampler, MediaCache, PluginManager, PluginScannerClient, PluginWorkerClient, ProjectStore, CommandDispatcher e PreflightService. Ajustar nomes à arquitetura real sem criar abstrações vazias.

### 13. Plano de implementação obrigatório

M0 — inventário de ambiente, pesquisa primária, análise de licenças, contratos entre módulos, escolha de UI e protótipo de duas interfaces. Provar também um ciclo LTC e uma janela VST3 antes de consolidar arquitetura.
M1 — aplicação compilável, reprodução, scheduler, masters, salvar/reabrir projeto e testes offline. Incremento funcional com 16 vozes, sem confundir este marco com a meta final.
M2 — multi-interface, ASRC, falhas de hardware e medição; escalar para 128 vozes e 32 masters com benchmark documentado.
M3 — modelos de clips, editor não destrutivo, timeline, lista de cues, pads e formatos de áudio.
M4 — VST3 em pistas e masters, scan, estado, compensação de latência e isolamento runtime.
M5 — MIDI IN/OUT, LTC/MTC IN/OUT, sincronização, políticas de perda/salto e monitorização.
M6 — docking/touch/layouts, centro de configurações, preflight e gravação dos masters. Persistência deve evoluir com cada módulo, não ser adiada até aqui.
M7 — ensaios de carga/falha, portátil/instalador Windows, manual, licenças e pacote fonte reprodutível.

Em cada marco: implementar, compilar, testar, corrigir e atualizar docs/PROGRESS.md e docs/REQUIREMENTS_TRACEABILITY.md. Um incremento utilizável não significa que o produto completo esteja terminado. Não omitir requisitos obrigatórios para declarar sucesso. Funções sem implementação não aparecem como botões ativos. Sem hardware disponível, usar simuladores e marcar testes físicos pendentes.

### 14. Critérios de aceitação e testes

- Render offline determinístico com sinais conhecidos, sem depender de ficheiros comerciais. Validar soma, ganho, pan, fades e matriz de canais por amostras.
- Arranque de grupo/stems com desvio zero de amostras no mesmo domínio de relógio; não aplicar este critério a conversores físicos com relógios independentes.
- Scheduler correto com eventos a meio de um bloco, pause/resume, loop, seek, retrigger, cancelamento e auto-follow após stop.
- Preview/click ausentes do PA nas configurações de teste; missing device nunca provoca fallback automático.
- PANIC funciona mesmo com fila de comandos cheia e plugins com tail; nenhum evento futuro retoma reprodução.
- Dois ou mais dispositivos com simulação de deriva positiva/negativa e buffers diferentes; medição física de alinhamento quando houver hardware. Documentar erro residual e latência em vez de inventar garantias.
- Meta final inicial a medir: 128 vozes estéreo/32 masters a 48 kHz, buffer 256 num PC de referência identificado; teste contínuo de 4 horas sem plugins e perfis separados com plugins identificados, LTC e gravação. Medir também buffers 128/512 quando suportados. Meta não é garantia universal; publicar CPU, memória, xruns e hardware/driver/plugins utilizados.
- Stress de importação, scrolling, waveform, saving e editor VST durante reprodução, sem interrupções atribuíveis à UI.
- Plugins de teste com latência fixa/variável, tail, layout inválido, estado grande, crash e hang. Verificar diferença entre scan seguro, host em processo e host isolado.
- Guardar/reabrir restaura cues, routing lógico, estados VST e envelopes; nunca inicia reprodução.
- Remover USB, alterar dispositivo Windows, perder o endpoint principal, reconectar, disco lento e media em falta.
- Testar 44,1/48/96 kHz, buffers suportados, Unicode, HiDPI e foco de teclado em janelas de plugins.
- Testes Windows reais necessários. CI sem hardware cobre domínio, render offline, serialização e drivers simulados; não substitui ensaios ASIO/WASAPI físicos.

### 15. Entregáveis e primeira ação

Entregar código, CMakePresets, instruções de build, projeto de demonstração com sinais gerados, arquitetura, matriz de compatibilidade, lista de licenças, testes, manual pt-PT, lista honesta de limitações e pacote Windows quando for possível compilar.

Na primeira resposta: resumir os requisitos em poucas linhas, mostrar a arquitetura e iniciar a inspeção do ambiente e a Fase 0. Consultar APIs reais antes de usar; não inventar métodos JUCE. Não entregar só um plano nem só uma imagem. Persistir até obter incremento compilável, descrevendo exatamente o que foi testado e o que depende do meu equipamento.

### 16. Editor básico de áudio e timeline — especificação funcional

Editor não destrutivo: preservar os ficheiros originais e guardar uma lista de decisões de edição. Um AudioAsset referencia a origem; ClipRegion referencia intervalos em amostras, gain/envelope, fades e colocação temporal. Nunca alterar o original ao arrastar um limite. Partilhar assets, não estados mutáveis de reprodução.

Ferramentas obrigatórias:
- Seleção por arrasto e por valores numéricos; zoom horizontal/vertical, zoom à seleção, ajustar ao conteúdo e deslocamento.
- Trim início/fim, split no cursor, apagar seleção com ou sem fechar intervalo (ripple explícito), copiar/cortar/colar regiões e duplicar.
- Juntar regiões numa composição e consolidar/exportar para novo ficheiro, preservando a edição original.
- Inserir silêncio, gain por região, fade-in/out, crossfade, normalização por peak e, se o analisador estiver implementado, por loudness com unidade/algoritmo identificados.
- Marcadores nomeados, regiões de loop, snap desligável a amostras, frames, grelha temporal ou beats quando houver tempo map.
- Undo/redo de todas as operações de edição; clipboard interno com referências válidas e política clara ao colar entre projetos.
- Pré-escuta sempre no Preview, transport independente do espetáculo. Scrub só em Preview e apenas se implementado; nunca sair pelo PA por defeito.
- Exportar WAV PCM 16/24-bit ou float 32-bit e FLAC quando suportado; sample rate/canais explícitos, dither ao reduzir bit depth quando apropriado. MP3/AAC export só quando encoder/licença/build estiverem validados.
- Export longo cancelável em background, progresso e estimativa; destino novo, sem sobrescrever original por defeito.

Alterar velocidade/pitch não faz parte do editor básico confirmado. Pode ser expansão futura, sem bloquear a entrega nem mostrar controlos fictícios.

Timeline multipista:
- Pistas nomeadas/coloridas, clips sobrepostos ou sequenciais, altura ajustável, mute, solo seguro, fader, pan, inserts e sends.
- Arrastar clips, trim, split, snap, crossfade, marcadores, regiões de loop e automação de volume/pan. Automação VST exige parâmetros realmente expostos e testados.
- Réguas em tempo absoluto/timecode e amostras; beats opcional quando houver mapa de tempo. Guardar posição absoluta com representação inteira/racional para evitar deriva por arredondamento.
- Definir TimelineSequence como entidade própria com origem, duração e transporte. Uma cue pode arrancar/pausar/parar uma sequência. Não criar motores diferentes para timeline e pads.
- Se uma sequência já estiver ativa, retrigger aplica a política declarada; não duplicar clips involuntariamente. Disparos manuais independentes continuam possíveis.
- Em edição, mover clips que já estão a tocar não provoca seek silencioso da instância atual; aplicar à próxima reprodução, salvo modo de edição ao vivo explicitamente ativado e implementado.
- Quando várias instâncias usam a mesma cue, efeitos por voz são independentes. Efeitos por pista são partilhados após a soma dessa pista. Tornar a diferença visível; nunca usar a mesma instância VST simultaneamente em duas threads.

Aceitação: cortar o meio de um ficheiro, inserir silêncio, aplicar crossfade, guardar, reabrir e renderizar produz resultado equivalente ao preview; o hash do original mantém-se igual.

### 17. Sistemas de áudio e compatibilidade Windows

Interpretar “todos os sistemas” como compatibilidade ampla comprovada, não garantia impossível de qualquer driver. Mostrar capacidades detetadas, limitações e estado disponível/indisponível.

| Backend/ligação | Requisito | Comportamento esperado |
|---|---|---|
| ASIO nativo | Obrigatório | Entradas/saídas, seleção de canais, painel do driver e buffers suportados; multi-driver só se comprovado. |
| WASAPI shared | Obrigatório | Saída partilhada; respeitar formato do endpoint, event-driven/low latency quando suportado. |
| WASAPI exclusive | Obrigatório | Abrir apenas formatos aceites e explicar dispositivo ocupado; fallback só por ação explícita. |
| DirectSound | Compatibilidade obrigatória | Backend legado, sem promessa de baixa latência. |
| MME/WaveOut | Avaliar e implementar se justificado | Backend legado opcional; não anunciar até existir build e testes. |
| WDM-KS | Avaliar e implementar se justificado | Adapter dedicado eventualmente via biblioteca apropriada; não é simplesmente um nome alternativo de WASAPI. |
| USB, HDMI, integrado, Bluetooth | Via backend disponível | Enumerar dispositivos reais; indicar latência/limitações, especialmente Bluetooth. |
| Dante/placas virtuais | Via driver instalado | Usar ASIO/WASAPI exposto pelo fornecedor; não prometer implementação nativa de Dante, AVB ou AES67. |
| JACK/ASIO bridges | Opcional, detetado | Testar apenas se instalado e disponível; não instalar drivers automaticamente. |

Não listar ALSA ou CoreAudio como backends Windows. Não transformar APIs de reprodução de jogos em requisito sem necessidade. Preferir um backend principal; PortAudio só como adapter justificado para cobertura em falta, evitando duplicação de enumeração e ownership.

Seleccionar os canais ativos de entrada separadamente dos de saída. A entrada LTC é necessária mesmo sem gravação de entradas. Aplicar formato/buffer com validação de capacidades, mensagem acionável e rollback quando possível. Não libertar automaticamente dispositivos ao perder foco da janela: o espetáculo tem de continuar.

### 18. Timecode LTC/MTC — IN, OUT, trigger e chase

Obrigatório na versão completa. Um painel mostra origem, destino, timecode HH:MM:SS:FF, formato, offset, direção, qualidade do sinal, estado de lock, tolerância e política. Há um relógio de autoridade por sequência. Múltiplas sequências podem existir; impedir que a mesma saída receba dois geradores de timecode incompatíveis.

Separar:
- LTC: timecode codificado em áudio, num canal dedicado.
- MTC: timecode em mensagens MIDI de sistema; não tem canal MIDI musical 1–16.
- MIDI Clock: tempo musical, 24 pulses por semínima, sem transportar por si só HH:MM:SS:FF.
- Word clock/relógio de amostragem: sincronização do hardware áudio, não substituída por LTC/MTC.

Formatos iniciais: 24, 25, 30 NDF e 29,97 DF/NDF, com taxas racionais exatas (30000/1001). 25 fps é apenas valor inicial editável. 23,976 e restantes variantes só após validar codificação, transporte e interoperabilidade, sem inventar identificadores MTC. DF altera numeração de frames, não elimina áudio nem frames físicos. Testar fronteiras de minuto, décimo minuto, hora e wrap de 24 horas; manter epoch interno para distinguir passagens.

LTC IN:
- Selecionar dispositivo/backend e canal mono de captura, nível de entrada e medidor; decoder antes de qualquer DSP musical.
- Desativar monitorização dessa entrada; nunca encaminhar LTC para PA/Preview por omissão.
- Timestamps relacionados com sample clock e offset/calibração; não usar apenas o momento em que a UI recebe um frame.
- Decoder em worker via FIFO ou via código provadamente limitado/RT-safe; qualquer latência introduzida é medida e compensada no cálculo da posição.
- Lock só após sequência configurável de frames coerentes, validação de rate/direção e deteção de descontinuidade; valor inicial proposto de 8 frames, ajustável.

LTC OUT:
- Gerador a partir do relógio áudio/transport da sequência e encoder validado; canal de saída dedicado reservado.
- Bypass de EQ, limiter, faders musicais, mute de pistas e efeitos. Controlo próprio de nível; valor inicial proposto -18 dBFS, ajustável e verificado com o recetor.
- LTC desarmado até escolha explícita de canal; conflitos de routing detetados. Não misturar LTC com música nem incluí-lo na gravação de masters musicais por defeito.
- Start/stop, offset e início/fim definidos; preroll configurável. Usar por defeito 01:00:00:00 como origem da sequência e 2 segundos de preroll, sem deslocar os eventos do espetáculo.
- PANIC para também o LTC; Stop musical pode ou não parar timecode, conforme política visível do projeto. Proibir comportamento implícito.

MTC IN/OUT:
- Quarter Frame (0xF1) e Full Frame SysEx, reconstrução completa, rate, direção, timestamps e correção temporal conforme especificação MIDI.
- Full Frame para locate e Quarter Frame contínuo durante transporte; cadência em scheduler de alta resolução, não timer visual.
- Ignorar pacotes inválidos/truncados; regras de perda, reacquisition e salto equivalentes a LTC. Full Frame locate não equivale automaticamente a PLAY.
- Não confundir MMC com MTC. Nunca filtrar MTC por canal musical; routing por porta e tipo de mensagem.

Modos por sequência, conforme escolha do utilizador:
1. Trigger only: disparar cues ao cruzar os seus tempos; não reposicionar áudio que já toca. No arranque a meio, cues passadas são ignoradas por defeito. Evento dispara uma vez por epoch/passagem, não em cada frame repetido.
2. Chase: posição da sequência segue a origem externa. Entrar a meio carrega os clips relevantes nessa posição, preroll/prebuffer e fade curto de entrada; atualização não pode voltar a disparar todas as cues passadas.

Perda de sinal: valor inicial proposto de 500 ms, configurável entre 0 e 5000 ms. Estados Unlocked, Acquiring, Locked, Holdover, PausedOnLoss e Error. Durante Holdover extrapolar pela última velocidade válida; se exceder tolerância, pausar apenas as sequências subordinadas, com rampa curta, cancelando os agendamentos associados. Cues manuais independentes continuam. Se sinal regressar dentro da tolerância, reacquirir sem duplicar eventos; depois de PausedOnLoss exigir rearme manual por defeito, com auto-resume opcional.

Saltos: threshold configurável, baseado no erro da previsão e não apenas em diferença entre frames consecutivos. Avanço/recuo cria nova epoch; cancelar eventos antigos. Em chase, seek com fade e reconstrução das automações no destino. Não enviar retroativamente Program Changes/MSC/SysEx perdidos sem regra explícita de chase de estado. Em trigger only, política de refire após retrocesso configurável, desativada por defeito. Reverse timecode detetado; se não houver reverse playback suportado, pausar e indicar, sem reproduzir para a frente incorretamente.

Timecode não sincroniza os osciladores das interfaces. Para drift pequeno em chase, definir controlo de correção suave separado do ASRC de endpoints; uma correção de posição não pode causar seeks a cada frame. Documentar quando há pequena alteração de velocidade e quando se faz seek. Grupos de stems usam a mesma correção. Testar jitter, perdas e deriva com fontes sintéticas e equipamento real.

Precedência: PANIC > intervenção manual de stop/pause > política do relógio externo > agendamento. Depois de stop manual, o próximo frame não pode reiniciar o áudio sem rearme.

### 19. MIDI IN/OUT completo para comandos e sincronização

Não incluir reprodução de .mid nem instrumentos VSTi: foram excluídos pelo utilizador. Implementar:
- Várias portas IN/OUT, enable individual, nomes persistentes e estado hotplug. Perfis por controlador e atribuições por projeto.
- MIDI Learn para notas, CC absoluto/relativo, Program Change e pitch bend; canal/porta, intervalo, inversão, toggle/momentary, debounce e soft takeover para faders.
- Normalizar Note On com velocity zero como Note Off. Não disparar GO nas duas mensagens de uma pressão.
- Mapping de GO, Stop, Pause, Resume, PANIC, cue/pad, volume/mute e snapshots.
- Envio programado de Note/CC, Bank Select e Program Change, SysEx validado, MIDI Show Control e MMC quando implementados conforme especificação. Limites de tamanho e velocidade para não saturar portas.
- Feedback de estado/LED/fader com perfis configuráveis; proteção contra loops IN->OUT->IN e MIDI Thru desativado por defeito.
- MIDI Clock IN/OUT, Start/Continue/Stop e Song Position Pointer com unidades corretas. MIDI Clock é independente do relógio timecode; mostrar qual comanda tempo e qual comanda posição.
- MTC da secção 18; painel monitor IN/OUT com timestamp, porta, tipo, canal quando aplicável, valores, filtro, pausa de visualização e export do log. Não registar tráfego síncrono na thread áudio.
- Scheduler timestamped, filas limitadas, prioridade às mensagens de sincronização e counters de drop. Nenhuma promessa de sample accuracy numa porta MIDI externa.
- Na perda de porta, desarmar mappings afetados e não ligar a outra porta automaticamente. Na reconexão, evitar disparos de mensagens antigas em fila.
- Avaliar Windows MIDI Services quando disponível no Windows/SDK reais, mantendo fallback compatível WinMM/JUCE. MIDI 2.0/UMP só anunciar após suporte completo comprovado, não por utilizar SDK recente.

### 20. Projetos reutilizáveis, portabilidade e gravação dos masters

Menus: Novo, Abrir, Recentes, Guardar, Guardar como, Criar modelo, Exportar pacote portátil, Religar media e Recuperar backup.

Usar .cuedeck como manifest JSON versionado dentro de pasta de projeto e .cuedeckpack como arquivo portátil, ou alternativa documentada com o mesmo comportamento. Armazenar cues, timeline/edições, pads, assets, matrizes, 32 masters, plugins/presets, MIDI mappings, timecode/políticas, notas e layouts associados. Guardar nomes/IDs de dispositivos como preferências de perfil, sem auto-fallback perigoso.

Guardar por defeito copia os media importados para a pasta do projeto; oferecer modo de referências externas explícito. Deduplicar por hash. Exportar pacote mostra ficheiros incluídos/em falta, espaço e progresso. Cache de waveform/PCM é regenerável e distinguida dos originais. Plugins terceiros não são empacotados; guardar estado e relatório de dependências.

Autosave inicial de 60 segundos, 10 versões rotativas, configurável. Snapshot consistente em background. Duas instâncias não editam silenciosamente o mesmo projeto: lock de escrita com abertura read-only da segunda. Migrações fazem backup; versões futuras não são abertas em modo de escrita. Save As cria identidade nova mantendo a origem; modelos geram novos IDs.

Layouts: perfil global por máquina e associação opcional por projeto; ao abrir num ecrã menor, recuperar janelas fora do ecrã e preservar uma cópia do layout original.

Gravação apenas de masters:
- Selecionar quais masters gravar; um ficheiro por master ou multicanal com mapa explícito. Tap padrão pós-fader/pós-inserts e antes de conversão/ASRC para dispositivo; opção pre-fader identificada.
- WAV 24-bit/float32, mesma taxa do motor; RF64 ou segmentação segura antes do limite RIFF, conforme implementação validada.
- FIFO por stream, escrita em worker, armazenamento pré-validado e counters de overrun. Disco lento/cheio pode parar gravação com aviso, nunca parar áudio do espetáculo nem bloquear o callback.
- Armar, gravar, parar, elapsed, espaço, destino e nomes únicos. Parar deve finalizar headers em background. Recuperar ficheiros incompletos quando possível.
- Gravar metadata de tempo e timecode de início; usar BWF só se implementado corretamente. Marcas de cues em sidecar se não suportadas no contentor.
- PANIC silencia playback e deixa gravação continuar por defeito para registar o incidente; opção configurável. Abrir projeto nunca inicia gravação automaticamente.

### 21. Painéis, toque e adaptação real a ecrãs

Um monitor tátil é o fluxo principal. Expansão para vários monitores deve ser possível, não obrigatória. Todos os painéis vêm de um PanelRegistry com IDs estáveis. Catálogo: Cues, Pads, Timeline, Editor, Biblioteca, Inspector, Mixer, Routing, Timecode, MIDI Monitor, Gravação, Diagnóstico e Notas.

Operações: Adicionar painel, Mostrar/Ocultar, Acoplar em lados, Agrupar em separadores, Desacoplar em janela, Redimensionar por splitters, Maximizar temporariamente, Bloquear layout, Guardar layout e Restaurar layout. Painéis duplicáveis apenas se suportarem vistas distintas do mesmo modelo; duplicar vista de mixer não duplica processamento. Fechar vista não apaga conteúdo nem interrompe reprodução.

Presets: Preparação, Espetáculo tátil, Timeline e Mixer. Menu Janela acessível mesmo se todos os painéis forem fechados; transporte e PANIC permanecem recuperáveis/visíveis em espetáculo. Docks de config não ocupam o transporte. Arrastar para reorganizar só com layout desbloqueado; em palco evitar mover painéis ao tentar tocar num fader.

Responsividade desktop: usar medidas lógicas/DIP, mínimos por painel, layouts e scroll virtualizado. Em largura insuficiente trocar painéis lado a lado por tabs ou recolher secundários; não encolher tudo até ficar ilegível. Mixer mostra subconjunto de strips com scroll; nunca tentar caber 32 masters no mesmo ecrã. Cue table com colunas configuráveis, fixar Nome/Estado, números tabulares e scroll adequado.

Modo touch: alvos pelo menos 44 DIP, GO/PANIC maiores, splitters com área de toque alargada, scroll por arrasto separado de drag-and-drop, menu por botão visível/pressão prolongada, teclado numérico para dB/tempo e alternativa a gestos. Toque rápido não aciona dois eventos mouse+touch. Dois dedos em dois faders só se multitouch estiver implementado/testado; caso contrário indicar limitação e não interpretar como gesto errado.

Testar 1366x768, 1920x1080, 2560x1440, 4K, escalas 100/125/150/200%, alteração de DPI e desconexão de monitor. Tamanho abaixo do mínimo útil mostra modo compacto, sem esconder controlos críticos. Escala UI ajustável separada de zoom waveform/timeline. Não depender de hover para instruções essenciais.

Visual: refinar o mockup anterior, agora CueDeck. Menos bordas pesadas, agrupamentos claros, ícones consistentes, sombras mínimas, sem brilho neon. Usar os tokens já definidos e um design system em código. Animações curtas só para UI; opção reduzir movimento. Não usar animações ou GPU como relógio do áudio. Se renderer acelerado falhar, a UI deve ter fallback e o motor continuar.

### 22. Centro de configurações — cobertura e comportamento

Criar uma única janela/painel Configurações, pesquisável, com categorias e ligação direta a partir dos módulos. Cada parâmetro exposto tem ajuda curta, unidade, intervalo, valor padrão, scope Global/Projeto/Dispositivo, dependências e indicação de quando se aplica. Usar um registry/schema de settings para evitar parâmetros órfãos espalhados.

Categorias obrigatórias:
1. Geral: idioma, projetos recentes, arranque parado, autosave, backups, pastas, perfil e suspensão.
2. Áudio: backend/dispositivos, canais, sample rate, buffers, clock principal, resampling, ASRC, latências e políticas de perda.
3. Routing/Masters: nomes/tipos, sends, canais, prevenção de feedback, preview, click, reserva LTC e grupos DCA.
4. Reprodução/Cues: retrigger, polifonia, limites, GO/advance, fades, loops, preload, cache, comportamento em erro.
5. Editor/Timeline: snap, unidades, zoom, ripple, fades e destinos de export.
6. Plugins: diretórios, scan/quarentena, isolation, CPU, tails, PDC e política de falha por bus.
7. Timecode: fonte/destino, rates, offsets, preroll, lock, tolerância, reacquisition, chase e routing LTC.
8. MIDI: portas, Learn, mappings/perfis, feedback, Clock/MTC/MMC/MSC, filtros e loop prevention.
9. OSC/controlo: enable, interfaces, endereços/portas, acesso e atalhos; não requerer internet.
10. Gravação: masters, taps, formato, segmentação, destino, nomes e políticas de disco/PANIC.
11. Aparência/Janelas: tema, contraste, escala, touch, densidade, layout, painéis, animações e atalhos de foco.
12. Desempenho/Diagnóstico: medidores/UI refresh, limites de memória, counters, logs e export de diagnóstico.
13. Sobre/Licenças: versão, commits/dependências e acesso ao código-fonte.

Aplicar/Cancelar para alterações transacionais. Preview de aparência reversível. Alterações áudio que exigem restart são identificadas e não executadas silenciosamente durante playback; em Espetáculo ficam bloqueadas. Defaults por categoria, importar/exportar perfis e validação de incompatibilidades. Definir precedência: default < global < projeto < override de sessão; hardware usa perfil local explícito e não se mistura com routing lógico. Segredos/tokens de controlo remoto não entram em export normal.

“Configurar tudo” significa todos os comportamentos suportados relevantes ao operador, não expor invariantes internas que podem corromper o motor. Settings avançados ficam documentados com limites. Novas funções exigem registo dos respetivos parâmetros neste centro.

### 23. Pesquisa de projetos e uso do MCP REA

O utilizador tem REA instalado no Cursor, mas não forneceu aplicações locais de referência. Pesquisar documentação, programas gratuitos e GitHub; não presumir apps instaladas. Preferir leitura de código aberto à engenharia reversa quando o código existe.

Candidatos para investigar (não são dependências aprovadas automaticamente):

| Projeto oficial | Papel possível | Decisão obrigatória antes de integrar |
|---|---|---|
| JUCE — https://github.com/juce-framework/JUCE | Motor, DSP, drivers e hosting VST3; AudioPluginHost como exemplo | Versão, módulos, licenças aplicáveis e comportamento RT. |
| Tracktion Engine — https://github.com/Tracktion/tracktion_engine | Modelo de clips/edição/timeline e grafo | Comparar adoção versus motor específico; GPL/comercial e licença JUCE separada; não montar dois motores sobrepostos. |
| libltc — https://github.com/x42/libltc | Encoder/decoder LTC | API, licença exata da versão, RT-safety, buffers, offsets e build MSVC. |
| ltc-tools — https://github.com/x42/ltc-tools | Vetores e ferramentas de teste LTC | Usar como ferramenta de comparação, verificar licença/dependências. |
| Qt QDockWidget — https://doc.qt.io/qt-6/qdockwidget.html | Docking/janelas | Provar integração com motor/editor VST e persistência de layout. |
| Qt ADS — https://github.com/githubuser0xFFFF/Qt-Advanced-Docking-System | Alternativa de docking mais avançado | Conferir licença da versão exata; forks/versões não têm necessariamente os mesmos termos. |
| Windows MIDI Services — https://github.com/microsoft/MIDI | MIDI moderno Windows | Compatibilidade OS/SDK e fallback; não presumir instalado. |
| PortAudio — https://github.com/PortAudio/portaudio | Adapter alternativo de backends | Só incluir se resolver requisito que o backend principal não cobre. |
| Qtractor — https://github.com/rncbc/qtractor | Referência de sequenciador áudio/MIDI | Referência de arquitetura/UX, não tratar como base Windows pronta; verificar licença antes de reutilizar. |
| MultiPlay — https://www.da-share.com/software/multiplay/ | Referência gratuita Windows de cues | Gratuito não significa open source; observar fluxo, não copiar código/assets sem licença. |
| REA — https://github.com/morluto/rea | Investigação assistida e diagnóstico | Enumerar MCP tools/version/providers disponíveis antes de invocar. |

Criar docs/research.md com URL, data, versão/commit, licença, plataforma, manutenção, funcionalidade observada, decisão Integrar/Referência/Rejeitar e razão. Não clonar tudo indiscriminadamente nem incorporar código só por estar no GitHub. Dependências fixadas, notices e fontes correspondentes incluídas na distribuição conforme a licença. Como o produto é open source, propor licença compatível com a composição efetiva; não assumir que “grátis” resolve compatibilidade de licenças.

REA: usar tarefas delimitadas, como reproduzir um bug de foco do editor VST, examinar o ciclo de abertura de dispositivo, observar serialização ou comparar comportamento de uma aplicação de referência obtida legitimamente. Cada investigação gera hipótese, passos, evidências, limitações e teste equivalente para CueDeck. Código e documentação públicos têm prioridade. Se o REA não estiver disponível, seguir com análise de fontes e testes, documentando a limitação. Não inventar resultados de ferramentas nem copiar marcas/assets proprietários. Não usar REA para contornar licenças, DRM ou proteção de software.

### 24. Tarefas para múltiplos agentes no Cursor

Usar agentes apenas se o ambiente os suportar; caso contrário executar os mesmos pacotes sequencialmente. O coordenador é dono da arquitetura, API pública, schema e build raiz. Definir contratos e fixtures antes de trabalho paralelo. Cada agente tem diretórios e critérios de aceitação; não editar os mesmos ficheiros simultaneamente.

| Agente | Responsabilidade | Entrega verificável |
|---|---|---|
| Coordenador | Arquitetura, licenças, contratos, dependências e integração | ADRs, schemas, builds e matriz de requisitos. |
| Áudio/dispositivos | Engine, buses, routing, ASRC e performance | Render offline, duas interfaces, 128 vozes/32 masters e relatório de carga. |
| Cues/editor/projetos | Scheduler, clips, edição, timeline e persistência | Save/reopen, undo/redo e transições determinísticas. |
| UI/touch | Design system, docks, layouts, configurações | Casos de ecrã/DPI/toque e nenhuma lógica áudio dentro da UI. |
| Plugins | Scanner, host, estado, PDC e worker isolado | Plugins de teste com crash, hang, latency e tails. |
| Sync/controlo | LTC/MTC, MIDI e OSC | Fixtures, perda/saltos/rates e monitor de mensagens. |
| QA/distribuição | Testes de falha, gravação, installer e documentação | Relatórios reproduzíveis, pacote e checklist de release. |

Dependências: contratos -> motor/projeto mínimo -> integração de UI/editor/plugins/sync -> gravação/hardening -> release. UI pode trabalhar cedo com fixtures claramente identificadas como dados de desenvolvimento; nenhum dado simulado permanece no produto final. Pesquisa pode ocorrer em paralelo com protótipos, não adiar decisões indefinidamente.

Cada tarefa contém ID, requisito, ficheiros permitidos, dependências, testes, definição de pronto, commit e riscos. Usar branches/worktrees isoladas quando disponíveis. Coordenador faz integração sequencial, resolve conflitos e executa testes conjuntos. Agentes não mudam APIs partilhadas sem decisão do coordenador. Não confundir quantidade de agentes com qualidade; evitar fragmentar algoritmos que precisam do mesmo estado.

### 25. Testes adicionais obrigatórios e rastreabilidade

Criar docs/REQUIREMENTS_TRACEABILITY.md: requisito -> módulo -> teste -> estado -> evidência. Nenhum requisito obrigatório fica apenas num TODO.

- Editor: cortes/ripple/crossfade/normalização/export, originais intactos e undo/redo após guardar/reabrir.
- Timeline: entrada a meio, transporte conjunto, clips sobrepostos, loops e automação; cue e pad ativos simultaneamente sem duplicar a posição do motor.
- Timecode: encoder e decoder testados contra referência independente, não apenas loopback do mesmo código; ruído, amplitude, jitter, missing frames, rates e drop-frame nas fronteiras.
- MTC: Quarter/Full Frame, rate bits, tempo efetivo, forward/backward, mensagens fora de ordem e locate sem play.
- Perda: 500 ms inicial e limites configurados; cues manuais não param; rearme necessário após pausa; cancelamento evita disparos antigos.
- MIDI: feedback sem loop, NoteOn-zero, soft takeover, saturação, perda/reconexão, SysEx inválido e prioridade de sync.
- Configurações: export/import, defaults, scopes, valores inválidos, Apply/Cancel e restart bloqueado em espetáculo.
- UI: abrir/fechar/redimensionar todos os painéis durante playback, touch sem eventos duplicados, foco VST, layouts válidos após mudança de resolução.
- Gravação: todos os masters selecionados, tap correto, LTC excluído, gravação longa, disco cheio, buffer overflow e crash recovery; áudio de saída mantém-se.
- Escala: 128 vozes/32 masters é meta de processamento, não licença para prometer 128 cadeias VST pesadas em qualquer PC. Publicar perfis dry, DSP integrado e plugins concretos, com CPU RT máxima/percentis, latência, xruns, memória e I/O.
- Soak test mínimo de 4 horas; pelo menos um ensaio com LTC/MTC, gravação e edição de UI em simultâneo. Hardware ainda desconhecido: recolher modelos e drivers antes de afirmar compatibilidade física.

### 26. Como iniciar e continuar o trabalho

Não perguntar novamente decisões já confirmadas neste documento. Perguntas técnicas adicionais devem ser curtas, com opções quando o ambiente permitir. Equipamento ainda por definir não bloqueia domínio, UI e testes offline; bloqueia apenas certificação dos testes físicos correspondentes.

1. Ler o repositório e instruções locais; se vazio, criar estrutura mínima.
2. Inventariar MSVC/CMake/SDKs, capacidades MCP/REA e dependências disponíveis sem expor credenciais.
3. Criar docs/architecture.md, docs/research.md, docs/licenses.md, docs/PROGRESS.md e docs/REQUIREMENTS_TRACEABILITY.md.
4. Registar decisões de stack/licença, contratos de projeto/clock/commands/graph e plano de marcos.
5. Executar M0 e obter build que abre, reproduz um WAV e guarda/reabre um projeto; avançar pelos marcos restantes.
6. No fim de cada sessão, atualizar o checkpoint com comandos executados, testes, pendências e próxima tarefa exata. Na sessão seguinte retomar esse ponto.

Relatar resultados com precisão: implementado, compilado, testado automaticamente, testado em hardware ou pendente. Nunca dizer “software completo”, “sem latência” ou “compatível com todos os drivers” sem evidência. Não deixar o utilizador apenas com um plano: produzir incrementos funcionais e continuar até cumprir a especificação, respeitando limitações reais do ambiente.

## FIM DO PROMPT

## Como utilizar este documento

Entregar este ficheiro ao Cursor no repositório do CueDeck e pedir: “Leia o prompt mestre, trate as decisões confirmadas como requisitos e execute a secção 26. Use agentes quando disponíveis, mantendo um coordenador e testes por marco.” Não é necessário colar tudo em várias mensagens. A aplicação ainda não está implementada; este documento é a especificação de desenvolvimento.

## Fontes consultadas e referências de validação

Consulta em 12 novembro 2026. As metas, defaults e arquitetura são propostas de engenharia para CueDeck, não garantias dos projetos referidos. Verificar versões e licenças novamente no início da implementação.

- MultiPlay: https://www.da-share.com/software/multiplay/
- QLab — timecode e configuração: https://qlab.app/docs/v5/networking/using-timecode/ ; https://qlab.app/docs/v5/networking/timecode-cues/ ; https://qlab.app/docs/v5/fundamentals/cue-lists/
- JUCE funcionalidades: https://juce.com/features/
- JUCE devices: https://docs.juce.com/master/juce__audio__devices_8h.html ; https://docs.juce.com/master/classjuce_1_1AudioDeviceManager.html
- JUCE licença: https://juce.com/get-juce/
- VST3 e SDKs: https://www.steinberg.net/developers/vstsdk/ ; https://www.steinberg.net/developers/
- Microsoft WASAPI: https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi ; https://learn.microsoft.com/en-us/windows/win32/coreaudio/exclusive-mode-streams
- Qt docking: https://doc.qt.io/qt-6/qdockwidget.html
- Repositórios de libltc, Tracktion Engine, PortAudio, Windows MIDI Services, Qtractor, Qt ADS e REA: URLs oficiais na secção 23.

# CueDeck | Plano de execução para Cursor
12 de dezembro de 2026 · Windows x64 · C++/JUCE · pt-PT

Assume a coordenação do projeto existente. Implementa pela ordem abaixo, começando pela aba de atalhos. Em cada fase entrega uma alteração funcional e testes de comportamento. Passa à fase seguinte quando a anterior estiver validada no ambiente disponível. Se faltar hardware, indica o ensaio pendente e continua as partes independentes. Não termines só com uma proposta.

**Revisão 5 · Controlo web e ferramentas de áudio.** Consultar a secção 8. Priorizar a verificação do controlo web já existente nesta fase. Conservar as funcionalidades e decisões das revisões anteriores.

**Revisão 4 · Operação, preparação de áudio e reserva.** Ler também a secção 7. As oito decisões acrescentam funções às fases anteriores. Manter a prioridade dos atalhos. Não incluir histórico de disparos nem faders de grupo adicionais.

**Revisão 3 · Contadores de áudio em direto.** Ler a secção 6 antes de alterar o transporte. Integrar os IDs de reprodução e os comandos individuais com a fase 1, os avisos com as marcas de ensaio e o tempo de saída com o crossfade. A revisão 3 acrescenta informação aos ecrãs existentes. O exemplo CueDeck_Contadores.html é uma maquete interativa sem áudio, não uma dependência da aplicação Windows.

**Revisão 2 · Operação de áudio em direto.** Ler também a secção 5 antes de editar. Integrar 5A e 5B nos atalhos, 5C na preparação do motor, 5D no editor e 5E no GO. Manter as decisões anteriores, incluindo a exclusão dos pads do crossfade. A secção 5 prevalece em caso de dúvida. A primeira entrega continua a ser a aba de atalhos.

## 0 · Ponto de partida verificado

Revisão estática de [main · 141b3cf](https://github.com/andremonteiro1291-dotcom/CueDeck/tree/141b3cf11db3f3dbd50fbd03dbdb1a9a6f4dad25). Não foi feita compilação nesta revisão. Compara o HEAD local com esta base, lê instruções aplicáveis, git status, diff e alterações posteriores nas áreas abaixo. Preserva alterações locais. Se uma função já estiver concluída, valida-a e evita duplicação.

| Área | Evidência nesta revisão | Consequência |
|---|---|---|
| Teclas | MainComponent.cpp 1855–1920 trata Espaço, Ctrl+Espaço, Ctrl+., Esc, R e F12. CuesView.cpp 793–866 trata Enter, F2, filtro e reordenação. | Centralizar ações e manter proteções de foco e repetição. SettingsView não tem a aba pedida. |
| Seleção | CuesView desativa seleção múltipla. MainComponent.cpp 293 arma e chama GO em onPlayCue. Seleção passa por onCueSelected na linha 433. | Separar seleção, standby e reprodução. Não reutilizar onGo para Play. |
| Pausa | MainComponent.cpp 1995 decide retomar tudo se qualquer voz estiver parada/pausada. | Guardar exatamente as instâncias pausadas pelo comando geral. |
| Editor | CueInspector.cpp 438–605 já calcula a onda em segundo plano. Duplo clique permite recuperar ficheiro em falta. ProjectStore.h 51–58 já guarda limites, ganho, fades e transição. | Reaproveitar leitura, relink e região. Faltam cortes internos audíveis, envelope e exportação editada por cue. |
| Divergência | docs/office/agents/EDITOR.md menciona EditDocument, ClipRegion e TimelineView, ausentes da árvore src desta revisão. | Verificar histórico antes de recuperar código. Não restaurar a antiga timeline nem assumir que o editor está pronto. Corrigir a nota no fim. |
| GO | CommandDispatcher.cpp 215–257 e 541–579 lança a região e gere AutoFollow. AudioEngine.cpp 396–405 aplica cerca de 100 ms em stopCue. A envolvente de saída natural depende de fim explícito e ausência de loop, perto de 1285. | Criar transição por instância. Stop All afeta o âmbito errado e tem duração de recurso. Não o usar para a troca. |

## 1 · Aba Definições → Atalhos de teclado

UI + SHOW. Criar catálogo de ações com ID estável, nome traduzível, contexto, combinação predefinida e atual, condições de execução e política de repetição. Inspecionar também atalhos em janelas, menus, pads e teclas locais antes de reservar combinações. Usar um único caminho de execução por ação para botões e teclado. Integrar no dispatcher sem forçar comandos de edição pelo motor.

Mostrar pesquisa por tecla ou nome e categorias Transporte, Lista, Seleção, Edição, Pads e Aplicação. Cada linha permite capturar combinação, limpar e repor. Incluir Aplicar, Cancelar, Repor todos, Importar e Exportar JSON versionado. Assinalar colisão no mesmo contexto, identificar a ação anterior e permitir substituir explicitamente ou cancelar. Nunca perder o perfil anterior por importação inválida. Persistir por utilizador no computador via AppPreferences ou ficheiro adjacente em %APPDATA%/CueDeck. Abrir outro espetáculo não muda teclas. Atualizar tooltips e menus após aplicar.

Proposta inicial de teclas, ajustável após inventário de conflitos. Preservar os atalhos existentes que não colidam.

| Ação | Tecla proposta | Comportamento |
|---|---|---|
| GO | Espaço | Executar standby uma vez e seguir as regras da sequência. |
| Próxima / Anterior | Page Down / Page Up | Mudar só o standby elegível. Sem áudio e sem dar a volta nos extremos. |
| Subir / Descer | ↑ / ↓ | Mudar só a seleção visível. |
| Preparar seleção | Enter | Passar a linha ativa para standby sem tocar. |
| Play | P | Tocar ou retomar a cue de áudio ativa sem alterar standby, sem AutoFollow lateral e sem aplicar a caixa exclusiva de GO. |
| Pausa geral / Retomar | Ctrl+Espaço | Suspender tudo e na segunda pressão retomar só o conjunto pausado por esta ação. |
| Parar seleção | Shift+. | Parar instâncias das cues selecionadas. |
| Parar tudo | Ctrl+. | Manter fade geral e cancelamento de sequências. Não bloquear o motor. |
| PANIC / Rearmar | Esc / R | Silenciar e bloquear. Só o rearme explícito desbloqueia, sem reproduzir. |
| Seleção | Home, End, Shift+↑/↓, Ctrl+clique, Ctrl+A, Ctrl+Shift+A | Primeira, última, intervalo, alternar linha, todas as visíveis, desmarcar. Resolver conflitos existentes antes de atribuir. |
| Editor | Ctrl+E se livre | Abrir a cue ativa. Não substituir silenciosamente uma exportação existente. |

Distinguir visualmente linha ativa, seleção múltipla, próxima do GO e sons em reprodução. Manter IDs estáveis ao filtrar, reordenar e atualizar. Se não há seleção, Play não dispara nada. Com várias linhas, Play e Enter atuam apenas na linha ativa. Manter ações coletivas explícitas. Preservar restrições do modo Espetáculo. Não deixar funções antigas de renomear ou apagar atingir linhas erradas.

Ignorar repetição em GO, Play, Pausa, Stop, PANIC e rearme. Permitir repetição de navegação. Limpar estado de tecla ao perder foco. Em campos de texto, captura, diálogos e editor respeitar o contexto local, sem disparar GO por acidente. Preservar Esc de cancelamento nos diálogos e filtro. Manter PANIC visível e acionável durante a operação. Não capturar teclas noutras aplicações. Tratar teclado PT, AltGr e numérico. Na pausa geral, congelar fades e esperas internas. Não reativar instâncias terminadas, anteriores à pausa já pausadas, paradas ou invalidadas por PANIC.

Aceitação — abrir dois projetos e reiniciar, exportar/importar perfil, testar conflitos e JSON inválido, manter Espaço premido, escrever numa pesquisa, selecionar várias linhas filtradas, retirar seleção, preparar B e tocar A por Play. GO deve continuar a disparar B. Testar pausa parcial seguida de pausa geral e retoma.

## 2 · Editor de áudio simples por cue

EDITOR + AUDIO + PROJECT. Adicionar Editar áudio no inspetor e menu da cue. Janela redimensionável com posição recuperável mesmo após desligar um monitor. Conservar duplo clique para religar media em falta. Uma cue de cada vez, sem timeline multipista. Mostrar nome, duração, régua, posição, início/fim/duração da seleção, zoom ao cursor, ajustar à janela e onda real por canal. Usar cores CueDeck, controlos táteis e escala DPI. Onda calculada fora do áudio e UI, com cancelamento ao fechar ou trocar de ficheiro.

Operações aprovadas
- Arrastar para selecionar, ajustar extremos e introduzir tempos precisos. Remover trecho junta as pontas e reduz a duração. Silenciar mantém duração. Manter seleção elimina apenas o exterior. Desativar operações vazias ou que deixem a cue sem áudio.
- Ganho relativo em dB numa seleção, com leitura numérica. Permitir criar, arrastar e remover pontos na linha de volume, com rampas audíveis. Conservar o nível exterior ao editar uma seleção. Silêncio deve produzir zero. Ganho da cue e fader do master permanecem independentes.
- Desfazer/refazer por sessão de edição, repor original com confirmação, Aplicar e Cancelar. Avisar ao fechar com alterações. Aplicar afeta apenas esta cue e marca o projeto alterado. O ficheiro original e outras cues que o usam ficam intactos.
- Ouvir seleção, ouvir em ciclo, ouvir desde o cursor e parar pré-escuta. PREVIEW por defeito, sem mudar standby nem lançar AutoFollow. Validar o destino real. Se indisponível, mostrar aviso e oferecer PA apenas fora de Espetáculo mediante confirmação explícita por sessão. Nunca mudar de saída automaticamente. Impedir que a perda de PREVIEW envie som ao PA. Em Espetáculo bloquear edição e aplicação, manter acesso à operação.
- Exportar WAV novo com duração editada, cortes, silêncios e envelope. Proposta de formato PCM 24 bits, frequência original e canais de origem. Excluir processamento ao vivo, masters e fades dependentes de outra cue. Identificar claramente no diálogo o que será exportado. Proteger o original mesmo por caminhos equivalentes. Escrita temporária, cancelamento e validação antes de finalizar.

Implementação sugerida — modelo por cue com segmentos referenciando intervalos [início,fim) em amostras da origem, silêncio e pontos de ganho na linha temporal editada. Converter região antiga uma única vez, evitando aplicar trim duas vezes. Recalcular pontos, limites, duração, fades e loop ao cortar, preservando a curva nas fronteiras. Suavizar junções contra estalidos sem alterar a duração esperada. Nunca sobrescrever media. Serializar no ProjectStore com migração, duplicação independente, backups, pacote portátil e relink. Projeto antigo sem edição conserva o som original.

Partilhar o mesmo processamento entre onda editada, pré-escuta, reprodução e exportação. Opção simples para o primeiro incremento — gerar cache PCM por revisão em worker, com chave de origem, edição e formato. Nunca renderizar ao dar GO. Trocar revisão preparada de forma segura, conservar a anterior para vozes em curso e sinalizar preparação ou erro. Reconstruir cache após abrir noutro PC. Não guardar caminhos temporários como fonte definitiva. Sem leitura bloqueante, alocação ou destruição de ficheiros no callback.

Aceitação — ficheiro de 10 s a 48 kHz. Remover [3,5) dá 384 000 amostras por canal. Silenciar o mesmo intervalo mantém 480 000. Manter só a seleção dá 96 000. Aplicar −6 dB dá cerca de 0,501 da amplitude no interior. Confirmar rampas, undo/redo, cancelar, reabrir, exportar, comparar áudio e verificar hash original. Testar mono, estéreo, WAV, MP3, ficheiro longo, media ausente, duas cues da mesma origem e PREVIEW desligado.

## 3 · GO com substituição opcional e crossfade

SHOW + AUDIO + PROJECT. No inspetor de cada nova cue de áudio, junto aos tempos de fade, mostrar a caixa «Parar as cues anteriores ao dar GO». Predefinição proposta desligada, obrigatoriamente desligada em projetos antigos. Mostrar símbolo na lista e o efeito previsto no standby. Não criar categorias Música, Chuva ou Efeito. Todos os sons da lista obedecem à mesma regra.

- Caixa desligada — GO mantém os sons existentes e aplica a entrada normal da nova cue.
- Caixa ligada — ao iniciar a nova cue por GO, retirar todas as instâncias de áudio anteriores dessa lista, incluindo loops e áudio lançado por Play nessa lista. Os pads e a pré-escuta continuam mesmo quando usam o mesmo ficheiro ou master. Não alterar volumes de buses. Não afetar comandos MIDI, timecode ou outras listas.
- Se o Fade In da nova cue for positivo, ele tem prioridade. Todas as saídas e a entrada usam esse tempo. Se for zero, cada saída usa o seu Fade Out e a entrada usa o maior desses tempos. Se todos forem zero, troca imediata, sem os 100 ms do Stop All. Sem anteriores, usar o Fade In próprio. Nunca esperar pelo fim da saída para começar a entrada.

| Áudio anterior | Nova entrada | Resultado esperado |
|---|---|---|
| A sai em 5 s | B entra em 2 s | Ambas em 2 s |
| A sai em 4 s | B tem 0 s | Ambas em 4 s |
| A tem 0 s | B entra em 4 s | Ambas em 4 s |
| A e B saem em 5 e 2 s | C tem 0 s | A em 5 s, B em 2 s, C em 5 s |
| A e B saem em 0 e 3 s | C tem 0 s | A para já, B e C em 3 s |
| A tem 0 s | B tem 0 s | Troca imediata |
| A e pad em curso | B com caixa desligada | A e pad continuam |

Propostas para situações não decididas — aplicar a mesma regra ao GO manual por rato, tecla, MIDI e remoto. Manter AutoFollow e AutoContinue com a semântica atual, sem simular GO manual. Em grupos não cortar irmãos do mesmo disparo. Se uma instância anterior estiver pausada, removê-la sem a tornar audível e sem prolongar a entrada. Para cues já em saída, partir do ganho instantâneo e nunca aumentar o nível nem prolongar a saída existente.

Detalhes críticos
1. Distinguir ID de cue, ID único de reprodução, origem e geração de lançamento. Capturar alvos antes da entrada. Repetir GO na mesma cue não pode matar a nova instância. Rastrear a lista de origem mesmo que atualmente só exista uma.
2. Pré-validar ficheiro, cache, rota, capacidade de vozes e estado PANIC. Só iniciar saídas depois de garantir a entrada. Se falhar, preservar anteriores, standby e sequência. Não roubar vozes. Confirmar que o scheduler não avança irrevogavelmente antes do sucesso.
3. Enviar uma operação coordenada ao motor com início na mesma amostra para todos os canais e envios. Usar rampas por amostra e tempos finitos não negativos. Proposta inicial de curva linear em amplitude, sem duplicar Fade In na envolvente natural. Não recomeçar o fade de entrada em cada volta de loop. Respeitar fim natural mais cedo sem esticar áudio.
4. Distinguir fim natural, substituição, Stop e PANIC. Cancelar continuações das instâncias substituídas para evitar disparos fantasma. Não cancelar sequências independentes. Resolver GO rápido A→B→C, pausa durante a rampa, Stop All e PANIC prioritário. Libertar recursos fora do callback. Não usar stopAllWithFade, stopCue por ID indiferenciado ou fade do master para esta operação.
5. Serializar a caixa por cue, mantendo compatibilidade. Distinguir zero explícito de campo ausente na leitura do antigo fadeSec. Atualizar scheduler depois de editar os tempos. Testar persistência e reabertura.

Aceitação — executar todas as linhas da tabela contra amostras produzidas pelo motor. Verificar ganhos no início, a meio e no fim, blocos de 64/256/512 amostras, 44,1 e 48 kHz, GO duplo, fim natural, loops, falta de ficheiro, esgotamento de vozes, pausa e rearme. Comparar um pad isolado antes e durante a troca. Testar a mesma origem em pad e cue, múltiplos outputs e apenas um avanço de standby.

## 4 · Coordenação e entrega

COORD retoma os chats existentes quando disponíveis. Se uma sessão se perdeu, recuperar o estado por Git e Memory sem fingir retoma. Um especialista ativo por defeito, dois apenas se os ficheiros forem independentes. COORD atribui responsável único por MainComponent, ProjectStore e AudioEngine em cada fase. QA verifica integração e BUILD executa a configuração Windows disponível. Consultar Memory no arranque e fecho, Context7 para APIs da versão instalada, Exa para fontes primárias e REA apenas para dúvidas concretas de interoperabilidade autorizada. Evitar repetir pesquisas e chamadas que falharam sem nova informação.

Confirmar presets existentes, compilar Release x64 e executar testes relevantes em cada fase e a suite completa no fim. Incluir ensaio de 1280×720 a 4K e escalas 100–200%, atalhos PT e janela destacada. Não declarar validação física sem equipamento. Rever git diff e ficheiros novos. Atualizar docs/PROGRESS.md, docs/REQUIREMENTS_TRACEABILITY.md e estado dos agentes afetados de forma breve. Reportar ficheiros alterados, testes com resultados, limitações e próxima ação. Sem push nem publicação sem autorização.

## 5 · Operação em direto aprovada pelo operador

Apenas áudio. Aproveitar os ecrãs existentes. Ficam fora desta revisão a vista adicional de guião, a saída especial de loop, a redução de volume para fala, as deixas novas de fade por alvo e a escuta adicional em espetáculo. Mantém-se a pré-escuta do editor conforme a fase 2. A repetição de efeitos faz-se nos pads. Não criar um comando de repetir o último GO.

### 5A · Proteção do GO e desativação de deixas | SHOW, UI, PROJECT

1. A proteção existente transportKeyLatch cobre a tecla mantida. Acrescentar um intervalo mínimo entre GO manuais distintos, por espetáculo, inicial de 250 ms, configurável em milissegundos, com zero para desligar. Usar relógio monotónico e um único ponto de decisão para botão, teclado, MIDI GO e remoto. Não aplicar a Play, pads, automações, PANIC, Stop ou correção. Contar desde o último GO aceite, nunca prolongar por toques ignorados. Não enfileirar nem avançar o standby. Dar indicação curta no GO, textual e visual. Se a preparação falhar, permitir nova tentativa. Impedir submissões simultâneas da mesma operação ainda pendente.
2. Adicionar Ativar / Desativar à seleção simples e múltipla, menu de contexto e catálogo de atalhos. Guardar o estado de cada ID no projeto. Ausência do campo em ficheiros antigos equivale a ativo. Mostrar a linha riscada, legível, com símbolo e texto, e contagem ao abrir. Não apagar, renumerar, alterar ficheiros ou perder ligações. Permitir selecionar e editar uma linha desativada em preparação. Reativar não dispara.
3. Proposta de comportamento para desativadas — ignorar a linha inteira, incluindo o seu Wait e os seus disparos automáticos. Criar uma função de próxima/anterior elegível em CueScheduler, onde hoje advanceStandby incrementa o índice. Reutilizar em GO, navegação, encadeamentos automáticos, grupos e playlists. Se standby for desativado, preparar a próxima válida. Sem candidata, mostrar Fim da lista, sem repetir a última. Impedir Play e disparos MIDI/remotos diretos sobre IDs desativados. Se o som já toca, desativá-lo só impede disparos futuros. Respeitar o bloqueio de edição em Espetáculo.
4. Testar com relógio controlado — GO a 0, 100, 249 e 250 ms aceita apenas o primeiro e o último, mesmo com entradas diferentes. Com zero aceitar duas pressões distintas. Não travar AutoContinue imediato. Desativar 10–15, guardar, reabrir, passar de 9 para 16, voltar de 16 para 9 e reativar. Testar última linha, todas desativadas, grupos vazios e referências cíclicas sem bloqueios.

### 5B · Pads para efeitos repetidos | UI, AUDIO, PROJECT

PadBank.h tem número, nome, media, bus, cor, duração e etiqueta de saída. MainComponent.cpp 905–913 lança por número. Não há política individual de segundo toque nesse caminho. Confirmar persistência antes de acrescentar campos, pois ProjectStore.cpp desta revisão não mostra serialização de pads. Se faltar, incluir a definição completa e ID estável no projeto, pacote, relink, backups e duplicação. Nunca repor pads demo por cima de dados guardados.

Cada pad terá um seletor de modo, uma indicação de tecla e um controlo de prioridade para pré-carregamento. Mostrar o modo também por texto. Rato, toque e teclado usam a mesma ação.

| Modo | Exemplo | Resultado |
|---|---|---|
| Reiniciar | Campainha | Novo toque regressa ao início sem acumular cópias. |
| Sobrepor | Passos | Cada toque cria uma instância. Respeitar o limite de vozes, sem cortar uma voz alheia. |
| Tocar / parar | Ambiente longo | Primeiro toque inicia, segundo para as instâncias desse pad. Sem repetição automática implícita. |
| Enquanto premido | Buzina | Iniciar ao premir, parar ao soltar. Se acabar antes, não repetir salvo se houver opção de loop explícita. |

Preservar comportamento antigo por migração. Proposta para teclas configuráveis — disponibilizar Pad fixo e Posição da página ativa. Na primeira, escolher uma tecla do perfil local para uma ação estável e associá-la ao pad no espetáculo. Na segunda, usar o índice da página visível. Detetar colisões com transporte e editor. Funcionar a partir da lista, respeitando o foco de texto. Em modo premido guardar qual a instância iniciada, mesmo que a página mude. Ao perder foco, soltar captura, fechar janela, parar tudo ou acionar PANIC, resolver os disparos mantidos sem deixar som preso. Não alterar seleção ou standby. A correção do GO e o crossfade não atingem pads.

Testar quatro modos com o mesmo WAV em dois pads, tecla mantida, troca de página durante pressão, perda de foco, toques simultâneos, reabertura e colisão com Espaço. Verificar que repetir o efeito no pad não avança a lista.

### 5C · Preparar áudio antes do disparo | AUDIO, SHOW

AudioEngine.cpp cria o leitor e chama setSource com leitura antecipada a zero no caminho observado. Não confundir forma de onda ou ficheiro existente com áudio pronto. Integrar uma fila limitada de preparação em segundo plano com o estado do standby e a cache do editor. Proposta inicial — próximas duas cues de áudio elegíveis, incluindo filhos simultâneos necessários, mais pads marcados prioritários. Dar precedência à próxima deixa e limitar RAM e tarefas de disco. Preparar o início descodificado, incluindo o ponto de ensaio. Fazer streaming dos ficheiros longos. Não ocupar vozes de reprodução durante a preparação.

Mostrar A preparar, Pronto ou Indisponível com motivo na lista e nos pads. Reutilizar PreflightService para falhas reais de media e dispositivo. Atualizar quando mudar standby, conteúdo, edição, marca ou dispositivo. Cancelar tarefas obsoletas por geração. Não libertar buffers em uso. Não iniciar som sozinho ao terminar o carregamento. Se ainda não estiver pronto e não houver início seguro imediato, conservar áudio e standby e pedir novo GO. Sem leitura de disco bloqueante na thread de áudio.

Comparar tempo entre GO e primeira amostra em arranque frio e preparado. Registar frequência, buffer, formato, máquina, mediana, percentil 95, máximo e falhas. Testar ficheiro removido, formatos mistos, mudanças rápidas de standby, pressão de memória e pad disparado durante preparação. Não prometer latência sem medição.

### 5D · Marcas de ensaio por cue | EDITOR, SHOW

Os marcadores de lista já existentes não identificam um instante interno de áudio. No editor permitir adicionar, nomear, mover, eliminar e escolher marcas na onda editada, com tempo preciso e desfazer. Guardar por cue no projeto. Exemplo — «Entrada do ator» aos 00:42,500. Em Ensaio, escolher «Ensaiar a partir daqui» apenas para essa reprodução. Não alterar o início original, a próxima cue, o AutoFollow ou o áudio de outras cues. Mostrar a marca ativa e limpar o ponto temporário após uso, Stop, mudança de projeto ou entrada em Espetáculo. No GO normal voltar ao início definido.

Ao remover um trecho, deslocar as marcas posteriores e sinalizar as que perderam o áudio, sem as reposicionar silenciosamente. Silenciar mantém tempos. Validar o ponto ao religar media. Testar o exemplo, cortar 2 s antes da marca, verificar 40,500 s, desfazer e reabrir.

### 5E · Corrigir último GO | SHOW, AUDIO, UI

Ação distinta de Anterior, Stop All e PANIC, acessível junto ao transporte e por tecla configurável. Associar o último GO manual aceite à lista, ID da cue, geração, instâncias arrancadas e encadeamentos derivados. Não escolher o alvo pelo nome do ficheiro nem pela última voz do motor. Um GO recusado nunca substitui esse registo.

Ao corrigir, parar apenas as instâncias ainda ativas desse disparo e seus filhos, cancelar esperas e avanços pendentes da mesma cadeia, invalidar callbacks atrasados e voltar a preparar a cue original sem a disparar. Não mexer em pads, Play independente, outros GO ou no mixer. A correção não recupera o áudio anterior já interrompido pelo crossfade. Avisar disso no tooltip. Não tentar inverter mensagens externas já transmitidas. Se a cue foi removida ou desativada, indicar o motivo sem disparar outra. Invalidar o registo após uso, Stop All, PANIC ou troca de projeto. Permitir repetir o GO corrigido imediatamente por nova pressão explícita, mantendo proteção contra tecla mantida.

Testar um pad, uma cue antiga ainda ativa e um grupo errado com Wait e AutoFollow. Corrigir durante a espera e confirmar que o grupo para, o pad e o som antigo ficam intactos, nada dispara mais tarde e o grupo fica preparado. Repetir com mesmo ficheiro, GO recusado e GO durante crossfade.

### Entrega e fontes

Implementar por etapas com testes próprios. Os valores de preparação, os dois tipos de associação de teclas e o tratamento de casos extremos são propostas técnicas ajustáveis. O operador aprovou a proteção a 250 ms, desativação persistente, quatro modos de pad, atalhos configuráveis dos pads, pré-carregamento, marcas e correção do GO. Não alargar o âmbito para outros módulos do QLab.

- [QLab 5 | Workspace Settings](https://qlab.app/docs/v5/fundamentals/workspace-settings/) — intervalo entre GO e indicação de pressão ignorada.
- [QLab 5 | The Inspector](https://qlab.app/docs/v5/fundamentals/inspector/) — carregamento antecipado, desarmar e ignorar uma cue.
- [QLab 5 | Cue Sequences](https://qlab.app/docs/v5/fundamentals/cue-sequences/) — uma ação manual pode desencadear várias ações relacionadas.

## 6 · Contadores de áudio e operação individual | AUDIO, SHOW, UI, EDITOR, QA

### 6.1 · Aproveitar o código atual

Base 141b3cf confirmada novamente. AudioEngine.cpp 1102–1106 já calcula posição relativa à região, duração e progresso. CuesView.cpp 726 e 977 apresenta restante. PadsView.cpp 188–200 já tem decorrido, duração e barra. MainComponent.cpp 1656–1666 concatena vozes e esperas numa só legenda. TransportBar.cpp 53–57 e 118–128 dedica uma pequena zona debaixo da próxima cue a essa legenda. Substituir a concatenação por linhas reais. Preservar a visualização de Wait e o número da próxima deixa manual.

### 6.2 · Composição aprovada

- Lista de cues — Decorrido e Restante simultâneos em cada linha ativa, barra fina e duração original disponível separadamente. A linha sem reprodução não deve simular um relógio ativo. Se existirem várias instâncias da mesma cue, identificar ×N e mostrar na lista os tempos da mais recente, com acesso às restantes no painel. Esta última convenção é proposta técnica.
- Junto ao GO — painel integrado, compacto, exatamente três linhas de altura, com deslocamento para as restantes. Todas as reproduções têm igual importância, incluindo pads. Sem destaque principal. Uma linha por instância, não por saída física. Não duplicar envios para vários masters. Manter ordem estável de arranque. Reservar espaço mesmo sem sons. GO, próxima manual, Stop e PANIC não se movem quando entram ou saem sons.
- Cabeçalho com total em curso. Linha exemplo «Q12 · Tema principal   01:24   −02:36   0 dB   Pausa   Parar». Mostrar texto ou ícone inequívoco para pausa, loop e saída. Usar algarismos tabulares, colunas fixas, alinhamento consistente e contraste. Nomes longos são abreviados com acesso ao nome completo. Os tempos nunca são truncados. Em pouca largura, partir a linha em duas faixas internas mantendo três linhas lógicas e controlos táteis. Testar DPI e ecrãs pequenos sem sobrepor o GO.
- Decorrido em mm:ss e restante com sinal menos, sem décimas. Passar a hh:mm:ss a partir de uma hora, sem regressar a zero. Usar posição real da região editada, arredondar decorrido para baixo e restante para cima, sem mostrar zero antes do fim. Se não houver duração fiável, mostrar —. A pausa congela tempo, progresso e alertas. Diferenciar explicitamente a posição de uma marca de ensaio do tempo passado desde o disparo.
- Em loop mostrar tempo total reproduzido, sem contar pausas, e «∞ volta −00:12» até ao fim da volta. A barra reinicia a cada volta, sem aviso de fim definitivo. Durante uma saída antecipada trocar o restante por «FADE −00:04» até ao silêncio, respeitando o menor entre fim natural e fim da rampa. Não aplicar ao fade de entrada. O decorrido mantém-se.
- Expor Pausa/Retoma, Parar e volume em dB por instância, também para cópias do mesmo pad. Ganho transitório relativo, suavizado e independente dos outros sons, do mixer e do valor guardado. Proposta de duplo clique para repor 0 dB. Não guardar ajustes temporários no projeto. Paragem manual não equivale a fim natural. Não disparar AutoFollow por acidente. Não alterar seleção nem standby. A retoma não ultrapassa PANIC. Manter os botões associados à instância do início do gesto, mesmo que outra linha desapareça entre pressionar e soltar.

### 6.3 · Avisos aprovados

1. Limiar normal de 30, 10 e 5 segundos, configurável e desligável. Realce progressivo por cor, peso e símbolo, sem piscar nem emitir som. Proposta para efeitos curtos — só armar limiares estritamente inferiores à duração inicial, sem alertas automáticos de fim em sons de 5 s ou menos. A contagem continua sempre visível. Não gerar três avisos ao iniciar um fade de 4 s.
2. Se a linha em alerta não estiver visível, mostrar indicador clicável com ID, tempo e direção, por exemplo «Q14 · −00:05 ↓». Clicar desloca apenas o painel até à reprodução. Não acionar, selecionar, pausar ou mudar standby. Não fazer deslocamentos automáticos. Em empate mostrar o prazo mais próximo e +N para os restantes.
3. Reservar sinalização distinta para «AUTO · Q15 em 00:07» e «Próxima GO · Q16». Obter a previsão do encadeamento ativo no dispatcher e das esperas do motor. Não adivinhar pelo índice seguinte. Em grupos considerar o último filho relevante. Mostrar prazo só quando determinável. Se depender de uma ação externa ou loop indefinido, indicar AUTO sem tempo estimado. Cancelar ao parar, corrigir, substituir ou desativar. Nunca inventar uma espera para AutoContinue imediato. Não ocultar uma espera manual independente.
4. Adicionar às marcas de ensaio uma opção «Avisar em espetáculo», desligada por defeito, e antecedência por marca. Proposta inicial de 5 s. Exemplo — «Abrir cortina» na posição 01:32 começa a aparecer aos 01:27, chega a AGORA aos 01:32 e desaparece. Só indicação visual, sem comando externo, som ou avanço. Não abrir ecrã de guião. Guardar no projeto. Evitar repetições em pausa, saltos ou recálculo da UI. Em loop propor uma vez por execução, com repetição por volta apenas se explicitamente escolhida. Tratar marcas removidas pelo editor e cancelar alertas de instâncias terminadas.

### 6.4 · Implementação e ensaios

Reutilizar os dados do motor. Publicar ID de instância estável, origem, posição editada, total acumulado, duração, fase de loop, pausa, rampa restante, ganho temporário e geração. Não usar tempo do timer da interface como relógio de áudio. Usar um instantâneo coerente para lista, painel e pads. Nenhum trabalho gráfico, alocação, I/O ou bloqueio adicional no callback. Atualizar apenas linhas alteradas. Não reconstruir controlos durante ajuste de volume. A apresentação de AUTO e marcas é só leitura do agendamento.

| Ensaio | Resultado exigido |
|---|---|
| Ficheiro de 6 min, região 01:00–05:00, posição no ficheiro 02:24 | 01:24 e −02:36 em ambos os locais |
| Quatro sons, Q14 fora da vista a 5 s do fim | Três linhas fixas e indicador que revela Q14 sem alterar GO |
| Mesmo pad lançado duas vezes | Baixar 6 dB, pausar e parar uma cópia não altera a outra nem o projeto |
| Loop de 30 s após 68 s efetivos | 01:08 total e ∞ volta −00:22 |
| Saída de 4 s com 2 min por tocar | FADE −00:04, sem disparo indevido no fim |
| Pausa de 10 s e retoma | Os relógios e a marca não avançam durante a pausa |
| Q14 termina e lança Q15 automaticamente | Contagem AUTO correta, sem alterar a próxima manual fora das regras da sequência |
| Marca 01:32, aviso 5 s | Surge a 01:27, sinaliza uma vez e não dispara áudio |
| Perda de foco, scroll, fim de uma linha durante um gesto | Nunca se atua sobre outra instância |
| 60 min, cortes, ficheiro curto, 2 saídas, PANIC | Formatos corretos, sem alerta falso, duplicação ou contador órfão |

Referências de operação — [QLab 5, Active Cues](https://qlab.app/docs/v5/fundamentals/workspace/), [MultiPlay 3, Status](https://da-share.com/help/multiplay3/OSC-Control-Status.html) e [Ableton Live, Session View](https://www.ableton.com/en/live-manual/12/session-view/). Os três níveis de aviso, o painel de três linhas e o tratamento do fade seguem as escolhas do operador.

## 7 · Oito melhorias aprovadas para espetáculos

As decisões do operador estão nos títulos e nas regras de utilização. As soluções internas e os testes abaixo são propostas de execução. Confirmar o estado local antes de editar. Reutilizar funcionalidades existentes. Entregar 7A e 7B com a interface de operação, 7C com o editor e 7D como fase independente após estabilizar o motor e os comandos.

### 7A · Cronómetro no topo e duração prevista | SHOW, UI

1. Cronómetro de espetáculo no topo, HH:MM:SS, independente da posição das cues, do timecode e dos contadores individuais. Iniciar no primeiro GO manual aceite em modo Espetáculo, incluindo a via MIDI/remota equivalente. Ensaio, pad, Play de entrada, GO recusado e pré-escuta não iniciam a contagem. Permitir início manual antecipado, pausa no intervalo e retoma. Novo GO não reinicia nem retoma automaticamente um cronómetro já iniciado. Parar áudio, PANIC e corrigir GO não apagam o tempo. Usar relógio monotónico e somar intervalos ativos. Reposição deliberada com confirmação, sem perder tempo por uma simples troca de separador.
2. Mostrar estimativa por cena e espetáculo, com detalhe acessível sem ocupar a lista de sons ativos. Reutilizar grupos e marcadores existentes quando delimitarem cenas explicitamente. Calcular com durações editadas, esperas conhecidas, sobreposições e fades. Usar a maior duração em paralelo, somar sequências e descontar sobreposição uma só vez. Ignorar desativadas. Se houver GO manual com hora desconhecida, loop indefinido ou dependência externa, mostrar duração conhecida e lacunas claramente identificadas, sem prometer hora final. Não deduzir uma duração de cena pela simples soma de todos os ficheiros.
- Ensaiar primeiro GO rejeitado e depois aceite, pausa de intervalo de 10 min, retoma, troca de vista e reset. Verificar A de 60 s e B de 30 s com 5 s de sobreposição programada = 85 s. Em paralelo desde o mesmo instante = 60 s. Com disparo manual indeterminado assinalar a incerteza.

### 7B · Cadeado de espetáculo e saúde do áudio no topo | UI, AUDIO, QA

3. Reforçar o modo já existente com cadeado visível e estado textual. Enquanto bloqueado impedir editar, apagar, reordenar, arrastar media, mudar dispositivos, alterar routing, carregar outro projeto ou alterar a configuração de plugins. Centralizar as verificações para teclado, menus, rato e controlo remoto. Manter GO, preparação e navegação, pads, ajustes de volume ao vivo, pausa, retoma, paragem, correção, PANIC e rearme. Propor desbloqueio deliberado por pressão prolongada ou ação acessível equivalente. Nunca exigir desbloqueio para PANIC. Não criar dois estados contraditórios entre cadeado e modo Espetáculo.
4. Indicador compacto de carga do motor e interrupções detetadas. Calcular tempo de processamento relativo ao orçamento do bloco real, separado da utilização global do PC. Disponibilizar detalhe por dispositivo, pico recente, frequência, buffer, blocos atrasados e falhas reportadas pelo driver ou filas quando disponíveis. Identificar medições indisponíveis e distinguir risco de atraso de corte confirmado. Não inferir que o público ouviu um corte apenas porque houve um pico. Atualizar por instantâneos leves, sem I/O, bloqueios ou alocações acrescidas no callback. O indicador não deve deslocar o GO nem tapar PANIC.
- Validar todas as entradas de edição durante bloqueio, incluindo operações iniciadas antes de bloquear. Simular atraso e perda de dispositivo. Confirmar que os alertas não interrompem operação nem abrem diálogos modais em direto.

### 7C · Comparar volumes, normalizar e detetar silêncio | EDITOR, AUDIO, PROJECT

5. Ação «Analisar áudio» para seleção múltipla ou projeto. Apresentar LUFS integrado, pico verdadeiro em dBTP, diferença para referência e ganho proposto. Analisar a região efetivamente editada com envelope e ganho da cue, identificando o ponto de medição anterior aos efeitos em tempo real, faders e masters. Não prometer o mesmo volume acústico em saídas diferentes. Correr fora da thread de áudio, permitir cancelar e invalidar resultados após edições. Comparar apenas itens escolhidos para não igualar efeitos intencionalmente suaves.
6. Normalização opcional pelo valor LUFS indicado ou por uma cue escolhida como referência. Mostrar prévia por linha, permitir excluir itens, ouvir a comparação pelo percurso de pré-escuta aprovado, aplicar e desfazer em lote. Nunca alterar o original nem a cue de referência. Usar implementação validada de medição integrada e true peak. Ganho solicitado em dB = alvo − medição. Limitar aumento ao espaço disponível até ao teto configurado e indicar o alvo que não foi possível atingir. Não introduzir compressão automática. Não aplicar ganho a silêncio ou medição inválida. Nunca somar duas vezes a mesma correção. Guardar o resultado reversível na cue, sem alterar outras utilizações do ficheiro.
7. Deteção de silêncio inicial e final com limiar, duração mínima e margem ajustáveis. Considerar todos os canais, preservar ataques suaves e caudas. Mostrar duração e região sugerida na onda. Permitir ouvir antes e depois e aceitar início e fim separadamente. Sem cortes automáticos ou remoção de pausas interiores. Reutilizar o editor não destrutivo, rever marcas e duração estimada após aplicar. Bloquear aplicação em Espetáculo.
- Testar ficheiros de referência medidos, música com pico perto do teto, ficheiro silencioso, efeito muito curto, sinal apenas num canal, fade lento, reverberação final, duas cues da mesma origem, cancelamento e reabertura. Exemplo — de −22 para −18 LUFS seriam +4 dB. Com pico −2 dBTP e teto de teste −1 dBTP, aplicar no máximo +1 dB e indicar a diferença pendente.

### 7D · Segundo PC em reprodução paralela | COORD, SHOW, AUDIO, BUILD, QA

8. Decisão confirmada — duas máquinas ligadas a entradas independentes da mesa. A reserva reproduz em simultâneo no mesmo ponto. O operador mantém os canais da reserva fechados para o público e faz a comutação na mesa. Não iniciar comutação automática nem presumir controlo remoto da mesa. O áudio da reserva deve chegar às suas entradas físicas para poder ser conferido em pré-escuta na mesa. Verificar também envios pré-fader, monitores e gravação para não duplicar o sinal.

- Antes do espetáculo, emparelhar em rede local autorizada. Identificar claramente Principal e Reserva. Verificar versão, projeto, ficheiros por hash, revisões de edição, plugins relevantes e correspondência lógica de masters. Manter routing físico e drivers próprios de cada PC. Avisar divergências, não substituir o projeto em direto.
- Preparar e testar ambos os motores. Transmitir eventos aceites com ID, sequência, sessão, instante e posição, incluindo GO, pads, pause/retoma, correção, stops, PANIC, rearme explícito, fades e níveis temporários. Impedir duplicação por retransmissão, MIDI/timecode recebido nos dois PCs ou encadeamentos locais. Não enviar duas vezes comandos externos. Definir uma autoridade para cada origem. Não aplicar o filtro de 250 ms duas vezes ao mesmo evento.
- Sincronizar relógios, compensar latências medidas e observar continuamente diferença de reprodução, inclusive em loops. Mostrar posição relativa em ms, estado da ligação, alterações pendentes e prontidão. Detetar deriva real entre interfaces. Não prometer precisão à amostra ou passagem inaudível sem medições das saídas físicas. Evitar saltos bruscos de posição.
- Perda de rede sozinha não abre canais nem interrompe a reprodução já iniciada. Mostrar ligação perdida e permitir assumir manualmente a operação na reserva. Na passagem, isolar o principal na mesa antes de abrir a reserva. A máquina que regressa não pode reassumir sozinha, disparar eventos antigos ou duplicar comandos. PANIC tem prioridade em ambas, com controlo local disponível mesmo sem rede.
- Testar com as duas máquinas e a mesa, sem público. Verificar rota e isolamento canal a canal, simular falha do principal a meio da música, queda de rede, duplicação de evento, reconexão, fade, pausa e GO seguinte. Medir desfasamento no início e após ensaio prolongado. Documentar o procedimento de troca e deixar validação física pendente até ensaio real. Uma simulação em dois processos não comprova redundância de palco.

### Limites desta revisão

O operador recusou o histórico de disparos e o controlo adicional de grupos por fader. Manter o mixer existente. Usar apenas o estado transitório necessário à correção do último GO e sincronização, sem criar um histórico persistente de operação.

## Referências de utilização

- [QLab 5 | Atalhos](https://qlab.app/docs/v5/general/keyboard-shortcuts/) — distinguir a seleção do próximo GO.
- [QLab 5 | Cues](https://qlab.app/docs/v5/fundamentals/cues/) — comportamento das cues e transições.
- [Audacity | Envelope Tool](https://manual.audacityteam.org/man/envelope_tool.html) — pontos de controlo e alteração de volume ao longo do tempo.

As regras de duração e de exclusão dos pads são decisões específicas do CueDeck. Começa agora pela fase 1 e entrega a primeira alteração funcional.


## 8 · Controlo web nesta fase e ferramentas de áudio

### 8A · Verificar e completar o remoto existente

Não criar outro servidor ou outra aplicação. Base verificada em main 141b3cf. SettingsView.cpp 401–420 tem ativação e interface IP. RemoteHttpServer.cpp gere o servidor e RemoteControlApi.cpp 301–304 já mostra GO, Pause, Stop e Panic. A página consulta api/state a cada segundo. AppSession.cpp 2522–2665 fornece standby, contagem de vozes, lista, buses e slots e trata comandos. Esta revisão é leitura de código, sem ensaio de rede.

1. Começar por testar o interruptor de ativação ON/OFF em Definições → Remoto. Confirmar estado real do servidor, IP escolhido, porta, URL e QR. Se a porta estiver ocupada, mostrar a causa e nunca indicar ligado por engano. Ao desligar, impedir novos comandos e invalidar o acesso anterior. Desligar o remoto não deve parar a reprodução local.
2. Verificar num telemóvel e num tablet na rede local. Reaproveitar identificação de acesso, impedir comandos sem autorização e não guardar segredos nos registos. Testar bloquear e desbloquear o ecrã, perda de Wi-Fi e reconexão. Mostrar ligação perdida, desativar comandos com estado desatualizado e nunca reenviar GO automaticamente.
3. Confirmar que escolher uma linha permite preparar a cue correta para GO. Distinguir seleção de standby. Verificar se o dispatcher aceita o disparo antes de indicar sucesso. Aplicar proteção comum de 250 ms e deduplicação por pedido. Alinhar pausa e retoma com o comando geral aprovado. Stop All e PANIC permanecem distintos, sem rearme implícito.
4. Adicionar os contadores individuais aprovados na secção 6, com identificador por execução, nome, decorrido, restante, pausa, loop, fade, próxima cue e cronómetro do espetáculo. Não deduzir tempos da contagem de vozes. Medir atraso e carga da atualização, mantendo trabalho de rede fora do callback. Não apresentar comandos sobre um estado antigo após reabrir a página.
5. Conservar controlos existentes. Até decisão explícita, não acrescentar disparo de pads, volume por instância ou paragem individual à página web. Nunca remover o controlo de ganho de bus já existente. Usar orientação vertical e horizontal, sem confundir GO com PANIC.

### 8B · Ferramentas de áudio aprovadas

- Gerador de teste de PA. Apenas em preparação ou ensaio. Escolha explícita de dispositivo e canal, tom sinusoidal ou ruído rosa, ganho inicial muito baixo, começar em silêncio e exigir ação deliberada. Identificar a saída ativa e permitir parar imediatamente. Aplicar rampas curtas contra estalidos. Interromper ao perder a saída, fechar o teste, entrar em Espetáculo, Stop All ou PANIC. Sem redirecionamento automático. Verificar primeiro em renderização offline que os outros canais recebem zero.
- Medição por master. Mostrar LUFS momentâneo, curto e integrado, True Peak em dBTP e máximo retido. Medir depois da cadeia e ganho finais no ponto realmente enviado à saída. Confirmar o percurso do áudio antes de posicionar o medidor. Disponibilizar reposição manual da medição integrada e dos máximos. Não confundir com normalização por ficheiro. Validar com sinais de referência, estéreo, silêncio, soma de cues e cargas elevadas.
- Equalizador por cue. Inspecionar BuiltinEffects.cpp, que já inclui Frequalizer e referências a plugins externos. Reutilizar o processador disponível se adequado. Confirmar que altera apenas a cue selecionada e fica antes da soma dos masters, sem duplicar processamento em vários envios. Disponibilizar frequência, ganho, Q, bypass, reposição e gravação do estado por cue. Verificar por comparação de áudio, duas cues da mesma origem e reabertura do projeto.
- Limitador independente por master. Confirmar disponibilidade real do ZL Limiter referenciado em BuiltinEffects.cpp e evitar dependência obrigatória de uma instalação externa para o funcionamento pedido. Teto ajustável, bypass, indicação de redução de ganho e latência reportada. Garantir que o volume posterior não invalida o teto. Validar picos entre amostras se o modo for anunciado como True Peak. Conservar som de projetos antigos. Ativação inicial em novos projetos por decidir. Proposta provisória desligado, com ativação manual por master. Medir latência e testar com duas cues simultâneas e um segundo master independente.

### 8C · Limites desta fase

- Bitfocus Companion e Stream Deck ficam aprovados para uma fase futura. Não iniciar agora.
- Excluir controlo da mesa por OSC, lista independente de música ambiente e botão dedicado a preenchimento. Manter as playlists e pads existentes.
- Importação de guiões PDF ou Word sem decisão. Não implementar até confirmação.
- Entregar evidência de testes executados e distinguir verificações locais, ensaio físico no PA e controlo por rede real.

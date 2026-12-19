# CueDeck Failover | Ordem de implementação para o Cursor Agent

Implementa o CueDeck Failover nativo em Windows no repositório aberto. Este pacote substitui as decisões antigas sobre Sync. Lê AGENTS.md e os três documentos numerados nesta pasta. Abre primeiro as capturas 04, 06, 07, 08 e 09. Usa as restantes por fase. O HTML só ilustra a interface, sem rede, equipamento ou dados reais. O menu lateral da maquete navega por cenários e não deve existir no produto. Não criar uma aplicação web nem um segundo motor de reprodução.

1. Confirma git status, branch, git rev-parse HEAD, diferenças locais e versão remota disponível. Compara com f8c55d8229b397e62810bd5cbc3ec5c1ae3e5af7. Se houver alterações, adapta o plano. Não faças reset, pull automático, commit, push ou publicação. Preserva trabalho local e projetos antigos.
2. Executa as fases P0–P8 de 01-Plano.md. Começa por um teste que reproduza o problema de framing. Entrega alterações funcionais desde a primeira fase. Evita reanalisar repetidamente a árvore. Implementa o que falta e testa o que já existe. Não pares apenas com um relatório.
3. Reutiliza os mesmos chats dos agentes disponíveis. Coordenação controla contratos e CMake, CORE trata transporte/autoridade, PROJECT trata réplica, AUDIO trata vozes e automações, UI trata JUCE, QA trata falhas e validação. Um escritor por ficheiro. Sem esses agentes executa sequencialmente. Usa Memory para decisões sem segredos, Context7 e Exa para confirmar APIs, REA apenas para componentes próprios autorizados quando necessário. Se um MCP estiver indisponível continua pelo código local e documentação primária.
4. Faz checkpoints curtos em PROGRESS.md por fase com ficheiros, testes, falhas e próxima ação. Atualiza README.md, docs/licenses.md e third_party/THIRD_PARTY_UI_LICENSES.md conforme AGENTS.md. Revê instalação e desinstalação do Watchdog, dependências e licenças. Não modificar o fluxo de atualizações sem necessidade.
5. Usa os presets existentes, confirmando antes o ambiente. Regista saída efetiva.

~~~powershell
cmake --list-presets
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release --output-on-failure
~~~

6. Entrega a matriz de 03-Testes.md preenchida, capturas reais, limitações, instruções para dois PCs e como desligar o Failover. Distingue teste em memória, loopback, dois processos e dois PCs reais. Se faltar hardware, prossegue nos testes independentes e identifica os ensaios pendentes. Não declarar prontidão de palco sem medições.

Regras invioláveis — uma única autoridade, projeto local autónomo, reprodução do principal independente do backup, som de B ativo nas suas saídas, mesa sempre manual, sem comandos externos replicados, nenhuma promoção por mera perda de rede. Preservar edição, reprodução e abertura normal de projetos com Failover desligado.

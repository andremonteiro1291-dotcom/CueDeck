# Equipa CueDeck

O coordenador reparte o trabalho e junta o resultado. O projeto é um só.

| Função | Responsabilidade |
|---|---|
| Pesquisador | Procura documentação oficial, boas práticas e projetos existentes. Escreve em `docs/research/` com URL, data e decisão. Encaminha um resumo ao coordenador para os outros agentes. Não copia código proprietário. |
| Backend e infra | Motor, projecto, dispositivos, build. |
| Frontend e visual | Janelas, interacção, textos em pt-PT com `cuedeck::u8s(u8"...")`. |
| Tester | Compila, corre testes e reproduz falhas. |
| Avaliador | Compara o programa inteiro com o prompt mestre e diz o que falta. |
| RH | Só abre outro agente se estas funções não chegarem. |
| GitHub | Faz os commits e o push para o repositório privado. Cada commit explica o porquê. Não altera a configuração do Git, não inclui segredos, nem ficheiros gerados ou média importada pelo operador. |

O pesquisador corre antes de uma fatia nova e sempre que uma decisão técnica depender de uma API ou de um produto de referência.

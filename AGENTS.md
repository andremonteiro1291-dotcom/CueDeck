# Instruções para agentes (CueDeck)

## Documentação obrigatória em cada alteração

Sempre que for feita **qualquer** atualização ao projeto (código, plugins, funcionalidades, correções, builds, packaging), o agente tem de atualizar **em conjunto**:

1. **`README.md`** — estado atual do produto (versão, built-ins, VST3, instalação, build).
2. **`docs/licenses.md`** e **`third_party/THIRD_PARTY_UI_LICENSES.md`** — todas as dependências com licença exata e URL.
3. **Estrutura de pastas** e docs associados (`third_party/README.md`, packaging) se a árvore mudou.

**Nada é dado como fechado** sem esta documentação acompanhar o mesmo commit (ou o imediatamente seguinte na mesma tarefa).

## Identidade Git

- Autor/committer: identidade do André (`André Monteiro` / email noreply do GitHub).
- **Não** adicionar `Co-authored-by: Cursor` nem trailers de agentes nas mensagens de commit.
- Não alterar `git config` global; usar a config local do repositório.

## Idioma

Respostas e textos de produto/UI: **português de Portugal (pt-PT)**. Código/APIs em inglês quando for convenção.

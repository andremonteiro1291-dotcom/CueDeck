# Manual do utilizador (HTML)

Pacote visual do manual CueDeck, **multilingue** para operadores de som em teatro e eventos.

## Estrutura

| Caminho | Função |
|--------|--------|
| `index.html` | Entrada com escolha de idioma (reencaminhamento automático opcional) |
| `sobre.html` | Reencaminha para `&lt;locale&gt;/sobre.html` conforme preferência |
| `assets/manual.css` | Estilos partilhados por todos os idiomas |
| `assets/manual-lang.js` | Seletor de idioma e chave `cuedeck.manual.lang` no `localStorage` |
| `pt-PT/`, `en-US/`, `es-ES/`, `fr-FR/`, `de-DE/` | Uma pasta por locale, mesmos nomes de ficheiro |

Cada pasta de locale contém:

- `index.html` — capa e índice
- `sobre.html` — Sobre (nome estável em todos os idiomas, para o resolver da app)
- `01-arranque.html` … `09-atualizacoes-idioma.html` — capítulos

Os HTML dentro das pastas de locale referenciam o CSS com `../assets/manual.css`.

## Seletor de idioma

Em **todas** as páginas dentro de `&lt;locale&gt;/`, o bloco `.lang-switch` no topo liga à **mesma página** nos outros idiomas (ex.: `../en-US/02-cues.html`). Ao clicar, a escolha grava-se em `localStorage` com a chave **`cuedeck.manual.lang`**.

A página raiz `index.html` usa a mesma chave (ou `navigator.language`) para reencaminhar para `pt-PT/index.html`, etc. Use `?noredirect=1` para ficar na escolha manual.

## Como actualizar

1. Edite o texto na pasta do idioma correspondente (ou todas, se a alteração for transversal).
2. Mantenha a mesma estrutura de classes e secções entre idiomas.
3. Actualize o índice em cada `&lt;locale&gt;/index.html`.
4. O CSS comum só em `assets/manual.css` (inclui `.lang-switch`).
5. Opcional: regenere cópias com `python _generate_locales.py` se mantiver os dados em `_generate_locales_data.py`.

O Markdown `docs/manual-operador.md` permanece como nota técnica; o menu **Ajuda** na aplicação abre este HTML.

## Abrir localmente

Exemplos (ficheiro no disco ou servidor estático):

- `docs/manual/index.html` — escolha / redirect de idioma
- `docs/manual/pt-PT/index.html` — manual em português
- `docs/manual/pt-PT/sobre.html` — Sobre em português
- `docs/manual/en-US/sobre.html` — About em inglês
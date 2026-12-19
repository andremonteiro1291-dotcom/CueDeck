# Instruções para agentes (CueDeck)

## Ditar bugs → corrigir de uma vez (André)

1. O André **dita a lista completa** de bugs primeiro. **Não** interromper, **não** corrigir a meio, **não** rebuild, **não** fechar a app enquanto testa ou dita — salvo autorização explícita.
2. Só quando disser explicitamente para **corrigir**, aplicar **todas** as correcções pendentes **num único passo**.
3. **Um** build/Release **no fim** do lote. Avisar antes de fechar/reiniciar a app.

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

## Qualidade — testes e shell (permanente)

Nunca aceitar falhas evitáveis deste tipo:

1. **Comandos shell malformados** — validar a sintaxe PowerShell/bash **antes** de executar. Um comando que aborta o interpretador (erro de parse) **não** conta como corrida de testes. Preferir linhas simples; evitar constructos frágeis (`Select-Object` com vírgulas inválidas, aspas partidas, pipes partidos).
2. **Expectativas desactualizadas** — se o produto mudar unidades ou formato (ex. relógio com décimos: `1:24.4` em vez de `1:24`), actualizar os testes **no mesmo passo** da alteração de comportamento.
3. **Harness de áudio incompleto** — o callback do `AudioEngine` devolve silêncio se `scratchReady` for falso. Em testes offline, `AudioEngineTestAccess::initialise` tem de chamar `ensureScratchCapacity` (simular `aboutToStart`). Sem isso, `output_routing` / `vst3_output_chain` falham sem áudio real.

**Antes de declarar sucesso:** correr os testes com output completo e legível (`ctest --output-on-failure` e/ou o `.exe` do teste). **Qualquer falha** fica em `docs/PROGRESS.md` com a **causa raiz** (mensagem, código de saída, asserção), não só «falhou».

## Encoding UTF-8 (anti-mojibake)

- Fontes C++/headers e docs: **UTF-8 sem BOM**.
- MSVC: `add_compile_options(/utf-8)` no `CMakeLists.txt` (source + execution charset).
- Literais com acentos pt-PT: `u8"…"` + `cuedeck::u8s(...)` (nunca depender da code page do sistema).
- Antes de build/release: `scripts/Test-CueDeckEncoding.ps1` (também via alvo CMake `cuedeck_encoding_check` e `Build-CueDeckMsi.ps1`). Se falhar, **não** publicar.

## Builds para GitHub (obrigatório)

Sempre que for pedida uma **build nova para enviar ao GitHub** (Release, MSI, portátil, tag, release):

1. **Documentação e licenças (permanente):** actualizar **sempre**, no mesmo ciclo da build:
   - `README.md` — versão actual, instalação (MSI/portátil), built-ins/VST3, notas de release relevantes;
   - `docs/licenses.md` e `third_party/THIRD_PARTY_UI_LICENSES.md` — **todas** as dependências com licença exacta, versão e URL;
   - `third_party/README.md` / packaging se a árvore mudou.
   Sem README + licenças actualizados, a build **não** se considera pronta para publicar.
2. A janela de descarga (`UpdateProgressDialog`) **tem** de mostrar:
   - a **versão de destino** de forma destacada (ex.: «Vai atualizar para a versão 0.9.2»);
   - as **release notes** do corpo da release GitHub da tag mais recente (`ReleaseInfo::body`), formatadas de forma legível.
3. **Nunca** publicar ou declarar pronta uma build de atualização sem esta informação na UI de updates.
4. Manter barra de progresso, bloqueio de fecho durante a descarga, e checkbox «Reiniciar a app» (pré-seleccionado) no fluxo pós-descarga.
5. O `UpdateService` continua a obter o body via API `/releases/latest`; não inventar notas estáticas no binário.

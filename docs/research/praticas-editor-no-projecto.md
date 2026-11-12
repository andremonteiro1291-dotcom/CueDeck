# Práticas do documento de edição no projecto

Data: 2026-11-12

Consulta para guardar a edição não destrutiva dentro do JSON do projecto CueDeck, e para o que o GO não lê. Este texto não altera código. O schema actual é a versão 1: cues, buses e routing. Não há clips nem timeline. Um leitor da versão 1 ignora chaves que não conhece; só recusa outra `schemaVersion`.

O QLab guarda o espectáculo no workspace. A opção por omissão copia a média para a pasta do projecto e não duplica um ficheiro igual. O playhead é a posição de cada lista, não um ficheiro de áudio. Um cart não tem playhead nem ordem de GO: as cues disparam-se à parte e não podem ter auto-continue nem auto-follow. Páginas: [Saving, Managing, and Moving Workspaces](https://qlab.app/docs/v5/fundamentals/managing-workspaces/), [The Workspace](https://qlab.app/docs/v5/fundamentals/workspace/), [Cue Carts](https://qlab.app/docs/v5/fundamentals/cue-carts/).

No Ardour, uma região não é um ficheiro. Aponta para a origem, com início e comprimento. Encurtar, partir ou copiar não altera o áudio em disco. O documento da sessão é que descreve a estrutura. Ripple empurra as regiões à direita para fechar ou abrir o buraco. Slide deixa-as mover-se e sobrepor-se, sem esse empurrão. Páginas: [Working With Regions](https://manual.ardour.org/working-with-regions/), [Toolbox](https://manual.ardour.org/ardours-interface/the-toolbox/).

## O que entra no JSON

Um objecto `editor`, irmão de `cues`, não um campo solto dentro de cada cue de palco.

- **Asset.** `id`, caminho relativo, hash do conteúdo. O trim não escreve neste ficheiro.
- **Clip.** `id`, `assetId`, pista, posição na timeline em amostras.
- **Região.** Início e comprimento na origem, em amostras, mais ganho, fade-in e fade-out. O crossfade é o fade-out de uma região com o fade-in da seguinte, não um terceiro ficheiro.
- **Modo de edição.** `ripple` ou `overwrite`. Overwrite, aqui, é o Slide do Ardour: a edição ocupa aquele tempo e as regiões seguintes não se deslocam. Não é escrever por cima do WAV. Ripple desloca as posições das regiões à direita. O que fica gravado são as posições novas, mais o modo, para o gesto seguinte repetir a mesma política.

Uma cue de áudio pode ter um `clipId`. Sem ele, o GO continua a usar `startSec` e `endSec` como hoje. Com ele, a região é que diz o intervalo. Várias cues podem apontar ao mesmo asset. Não partilham o estado de uma reprodução em curso.

A versão do schema não sobe só por aparecer `editor`. O ficheiro antigo, sem essa chave, abre como agora.

## O que fica fora do GO

O GO lê a lista de cues e a standby. Não lê o zoom, a selecção do editor, o modo ripple no momento do arrasto, a cache de picos, nem a pilha de undo. A pré-escuta da edição vai para o Preview, não para o PA.

Mover uma região que já está a tocar não procura a instância actual. A posição nova vale na reprodução seguinte. O playhead da timeline e a standby da lista de cues são sítios diferentes. Os pads continuam um cart: grelha sem sequência e sem GO de lista. Não se guardam como clips da timeline.

Consolidar ou exportar cria um ficheiro novo. O original e a lista de regiões mantêm-se.

### Decisão: adaptar

Adoptar regiões que apontam para o asset, ripple como deslocação de posições, e o cart sem playhead para os pads. Adaptar o Slide do Ardour ao nome overwrite, sem tocar no ficheiro. Rejeitar um segundo formato de sessão. Rejeitar meter a timeline dentro do cart. Rejeitar o GO a percorrer o documento de edição ou a pilha de undo.

## Encaminhamento

Backend: `editor` opcional ao lado de `cues`, com assets, clips e regiões em amostras. Ripple grava posições novas; overwrite não as empurra. O GO não lê zoom, selecção, undo nem o modo de ferramenta. `clipId` vazio mantém `startSec`/`endSec`. Schema 1 sem a chave continua válido.
Tester: cortar e fazer ripple, guardar, reabrir, e o hash do original mantém-se. O GO de uma cue sem `clipId` não muda. Um pad não herda auto-segue da timeline. Mover uma região a tocar não salta a instância já em curso.
Evaluator: confirmar que overwrite não reescreve o WAV, que o cart não virou timeline, e que o scheduler não depende da pilha de undo.

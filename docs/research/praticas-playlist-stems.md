# Práticas de Playlist, grupo sequencial e stems

Data: 2026-11-12

Consulta para o corte seguinte ao tipo de cue. Este texto não altera código. O desenho dos três já está em `docs/research/praticas-tipos-de-cue.md`. Aqui fica a diferença que o próximo corte tem de respeitar, e o que não se promete entre relógios, já escrito em `docs/research/praticas-duas-interfaces.md`.

No QLab, Playlist é um modo de Group: um GO arranca o primeiro filho, o playhead passa para depois do grupo, e os filhos seguem um a um, com crossfade, loop e shuffle opcionais. Start First também salta o playhead para fora do grupo; os filhos que não estejam em auto-continue ou auto-follow são saltados. A página não descreve um cursor único de stems. Página: [Group Cues](https://qlab.app/docs/v5/fundamentals/group-cues/).

## Três coisas diferentes

| | Playlist | Group sequencial | Stems |
|---|---|---|---|
| O que o GO arranca | O primeiro item de áudio | O primeiro filho e a cadeia da transição dele | Todos os membros no mesmo índice de amostra |
| Quem vem a seguir | O item seguinte, quando o actual acaba sozinho | A transição de cada filho: Manual espera GO; Auto-continua e Auto-segue como na página da janela de cues | Ninguém. É um transporte, não uma fila |
| Onde fica a standby | Na primeira cue depois da Playlist | No filho Manual que a cadeia não arrancou, ou depois do grupo | Na primeira cue depois do grupo |
| Cursor | Cada item tem o seu | Cada filho tem o seu | Um só, partilhado |
| Em falta | Não arranca | Não arranca se o membro obrigatório falta | Não arranca se falta um stem |

Pause, seek, loop e resume dos stems aplicam-se a todos no mesmo passo. Nos outros dois, cada peça pausa por si.

Click e guia dos stems só saem pelo routing de click. Não caem no PA. Dois endpoints sem relógio comum não têm fase garantida: o desvio zero só vale no mesmo domínio de relógio.

## O que o próximo corte faz

- **Playlist — adaptar.** Tipo próprio, não um modo de Group. Um GO, itens em série, fade entre itens só se o tempo for maior que zero, loop e shuffle desligados até o operador os ligar. Um segundo GO não salta de item.
- **Group sequencial — adaptar.** Não é o Start First do QLab, que saltaria um filho Manual. A standby entra no grupo quando o filho seguinte é Manual.
- **Stems — adoptar.** Cursor único e arranque no mesmo índice de amostra. Membro em falta bloqueia o grupo inteiro. Não se promete o mesmo índice entre interfaces de relógio independente.

Rejeitar, neste corte, shuffle, o segundo GO da Playlist do QLab, pré-esperas de Timeline, e tratar stems como uma Playlist ou como um grupo sequencial.

## Encaminhamento

Backend: três caminhos separados. Playlist avança de item quando o actual acaba e deixa a standby fora da lista. Sequencial usa as transições dos filhos e deixa a standby no Manual seguinte. Stems partilham cursor e amostra de arranque; um em falta não arranca nenhum; pause e resume mexem em todos.
Tester: uma Playlist de três itens soa em série com um GO e o segundo GO não salta. Um grupo sequencial com o segundo filho em Manual espera esse GO. Dois stems pausam e continuam no mesmo ponto. Um stem em falta não deixa o outro sair. Click desse grupo não aparece no PA.
Evaluator: confirmar que a Playlist não ficou um quinto modo visual de Group, que o Start First não salta filhos Manuais, e que stems em duas placas soltas não foram dados como alinhados à amostra.

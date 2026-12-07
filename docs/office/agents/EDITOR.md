# EDITOR — Edição de áudio

## Responsabilidade

Formas de onda reais; trim, split, cortes, cópia, colagem e junção; silêncio, ganho, fades e crossfades; normalização, exportação e undo/redo; edição não destrutiva integrada com o projeto.

## Ficheiros que controla

`src/media/ClipRegion.*`, `src/media/EditDocument.*`, `src/ui/views/TimelineView.*`, `tests/unit/clip_region_test.cpp`, `tests/unit/edit_document_test.cpp`.

## Estado atual confirmado

Verificado por leitura de código:

- `EditDocument` suporta `splitClip`, `rippleDelete` e `trimClip` — operações não destrutivas sobre metadados. Os ficheiros originais não são alterados.
- **Não existe undo/redo.** O documento não guarda histórico nem pilha de comandos. Qualquer edição é definitiva até ser gravada no projeto.
- **A forma de onda é fictícia.** `TimelineView::paintWaveformStub` desenha um padrão; a própria UI diz "Forma de onda ilustrativa — não peaks do ficheiro".
- A barra de ferramentas do editor só tem "Dividir" ativo. A UI diz explicitamente: "Cortar / Silêncio / Normalizar / Exportar — ainda não neste marco".
- Pré-escuta do editor não está ligada ao motor ("Pré-escuta ainda não ligada ao motor").
- `TimelineView.h` tem `headerWidth { 168 }` e `visibleDurationSec { 60.0 }` fixos: não há zoom nem deslocamento.

## Decisões importantes

- Formas de onda fictícias **nunca** podem ser apresentadas como reais. Enquanto forem stub, a UI deve continuar a dizê-lo.
- Edição não destrutiva é requisito, não opção: o ficheiro original não muda.

## Última alteração

Nenhuma nesta sessão. Último trabalho em `src/media/` e `TimelineView` é anterior a `e2036dc`.

## Testes executados

`clip_region` e `edit_document` aprovados no baseline 39/39. Não cobrem desenho de forma de onda nem leitura de peaks.

## Problemas pendentes

- Sem peaks reais lidos do ficheiro.
- Sem trim, colagem, junção, silêncio, normalização, exportação nem undo/redo.
- Sem pré-escuta.
- Sem zoom na timeline.

## Próximo passo

Aguarda. Candidato natural depois de AUDIO-01: leitura de peaks reais a partir do ficheiro, substituindo o stub, com a UI a deixar de dizer que é ilustrativa apenas quando for verdade.

# ADR 0001 — Stack de UI: JUCE apenas

- Estado: Aceite
- Data: 2026-11-12
- Marcos afectados: M0+

## Contexto

O prompt mestre exige prototipar **JUCE com docking próprio** versus **Qt 6 Widgets + motor JUCE**, e escolher uma única stack num ADR. Riscos de Qt+JUCE: dois event loops, foco com editores VST, HiDPI/toque e custo de integração.

## Decisão

Usar **apenas JUCE** para UI e motor na aplicação CueDeck. Não adicionar Qt ao produto.

## Consequências

- Um message loop; editores VST alinhados com o host JUCE.
- Docking via componentes JUCE / layout próprio (M6), sem Qt ADS.
- Menor superfície de licenças (sem LGPL Qt no binário principal).
- Docking avançado tipo ADS fica por implementar; aceitável face ao risco de dual-framework.

## Alternativas rejeitadas

- Qt UI + JUCE audio: rejeitado para o produto (complexidade de integração não justificada em M0).
- Electron/browser/Python: fora de âmbito (prompt secção 1).

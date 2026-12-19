# Pesquisa — Definições com abas horizontais (item 8)

Data: 2026-12-15

## Fontes

- [Microsoft Win32 UX — Tabs](https://learn.microsoft.com/en-us/windows/win32/uxguide/ctrl-tabs): ≤7 abas horizontais numa só linha; sem scroll horizontal; scroll no conteúdo da página, não nas abas; mudar de aba não aplica definições.
- [Agentic Developer Cookbook — Settings Window](https://agenticdevelopercookbook.com/recipes/ui/windows/settings-window): janela redimensionável (mín. ~500×400); com &lt;5 categorias, tab bar no topo + painel abaixo.
- [JUCE TabbedComponent](https://github.com/juce-framework/juce/blob/master/modules/juce_gui_basics/layout/juce_TabbedComponent.h): `TabsAtTop`, `setTabBarDepth`, conteúdo gerido por aba.
- macOS HIG / preferências: toolbar de painéis no topo; título pode reflectir a aba activa; conteúdo independente por painel.

## Decisão CueDeck

- Abas numa **linha horizontal** no topo: **Geral · Áudio · Remoto · Atalhos** (como pedido no bugs.md).
- Painel de conteúdo **por baixo**, com viewport/scroll próprio.
- MIDI e Sync mantêm-se acessíveis neste ciclo: Sync fica sob **Áudio** como secção (mensagem “versão futura” no item 11); MIDI permanece no código até o item 9 o fundir em Atalhos — temporariamente acessível via aba Áudio (bloco MIDI no fim) **ou** secção interna; neste item 8 as abas primárias são as quatro pedidas; MIDI/Sync passam a secções internas de Áudio para não perder funcionalidade.
- Janela: o painel Definições no centro da app já cresce com a janela principal; reforçar layout responsivo (tab bar + conteúdo flexível). Opção de DocumentWindow flutuante fica fora deste item se o centro já redimensiona com a borboleta da app.

# UI — Interface e experiência de utilização

## Responsabilidade

Identidade CueDeck e recursos gráficos aprovados; interface pt-PT; adaptação a tamanhos de ecrã e DPI; utilização por toque; painéis redimensionáveis, ocultáveis, encaixáveis e destacáveis; layouts guardados; centro de configurações. Não apresentar funções simuladas como concluídas.

## Ficheiros que controla

`src/ui/views/CuesView.*`, `CueInspector.*`, `CueLibraryPanel.*`, `PadsView.*`, `MixerView.*`, `RoutingView.*`, `SettingsView.*`, `src/ui/TopBar.*`, `SideNav.*`, `TransportBar.*`, `LookAndFeelTokens.h`, `tests/ui/**`.

Não controla `src/ui/MainComponent.*` — pertence ao COORD.

## Estado atual confirmado

Verificado por leitura de código:

- Tokens de cor centralizados em `LookAndFeelTokens.h`; textos de UI passam por `cuedeck::u8s(u8"...")`.
- Painéis redimensionáveis com divisórias, visibilidade e dimensões guardadas localmente; "Repor layout" existe.
- Inspetor em separadores Geral, Áudio, Saídas e Notas.
- `RoutingView` edita nome, endpoint e canais por saída. **Não tem qualquer código de cadeia de plugins**, apesar de `BusDefinition::pluginChain` já existir e ser persistido.
- `TimelineView` mostra "Forma de onda ilustrativa — não peaks do ficheiro" e limita as ferramentas a Dividir. Isto está correto enquanto for verdade.
- `CueInspector.cpp` tem 1727 linhas; `TimelineView.cpp` ~600. Vigiar o primeiro.

## Decisões importantes

- Um controlo desativado com nota honesta é preferível a um controlo que finge funcionar.
- Em modo Espetáculo, alterações perigosas ficam bloqueadas com `setShowLockedHint`.
- A UI para a cadeia de plugins só deve ser construída depois de existir um contrato de processamento; caso contrário cria-se um editor que guarda dados que ninguém aplica — exatamente o estado atual.

## Sessão anterior

Houve uma tentativa em 2026-11-13 01:46 (subagente `8c723292`, escopo `RoutingView.h/.cpp`) para adicionar o editor de cadeia de plugins por saída. O transcript termina após a leitura inicial, sem alterações ao ficheiro. **Não há trabalho desta sessão para herdar.** Não é possível retomar esse chat (ver README).

## Testes executados

`cue_interaction`, `main_component_check`, `pads_inspector` aprovados no baseline 39/39. Nenhum cobre cadeia de plugins na RoutingView.

## Problemas pendentes

- Sem editor de cadeia de plugins (bloqueado por design até AUDIO-01).
- `TimelineView` sem zoom nem deslocamento.
- Sem ensaio de DPI/toque em hardware real.
- Sem painéis destacáveis.

## Próximo passo

Aguarda AUDIO-01. Depois disso, o editor de plugins na RoutingView passa a ter sentido e pode ser entregue com um contrato real.

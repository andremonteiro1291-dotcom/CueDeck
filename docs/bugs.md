# Lista de erros / bugs — CueDeck

Lista ditada para corrigir **um a um** (não é backlog de features).
Estado: `aberto` até ser corrigido e validado.

Plano de correção (prioridades, abordagem, dúvidas): [`plan.md`](plan.md).

## Abertos (por desenvolver)

3. **Pads em janela separada** — Nos pads também deve ser possível criar uma nova janela para poder arrastar isto para um monitor de dados, ou até um som monitor, para estarmos a ver os cues e os pads ao mesmo tempo. Deve haver um botão para retirar os pads daquela janela e colocá-los noutro monitor, numa janela separada; e deve ser possível isto com monitores normais ou com monitores touch — deve funcionar bem com ecrãs touch. Espelho principal+exterior (decisão 2026-12-15).
   - Estado: aberto (P5)
   - Notado: 2026-12-15

5. **Mixer — saídas (nome + roda dentada)** — Renomear as saídas e não só; configurações de cada saída acessíveis numa roda dentada que abre o menu/janela com tudo junto sem saltar entre menus; e possibilidade de desactivar saídas individualmente (usar só uma e desactivar as restantes).
   - Estado: aberto (P3)
   - Notado: 2026-12-15

9. **Atalhos MIDI** — A lista de atalhos deve incorporar a parte MIDI além da de teclado, permitindo receber comandos MIDI e fazer algo com eles. Escopo v1 amplo (decisão 2026-12-15).
   - Estado: aberto (P6)
   - Notado: 2026-12-15

14. **Output MIDI por cue (ao arrancar)** — Em cada nova cue (ex. cue de áudio), deve haver uma opção de output MIDI para enviar para um outro dispositivo ao arrancar a cue. Exemplo ditado: cue «Nibi» — poder configurar um output MIDI por cue que dispare quando a cue arranca.
   - Estado: aberto (adiado)
   - Notado: 2026-12-15

## Para rever

*(vazio)*

## Corrigidos (validados 2026-12-16)

2. **Pads ↔ biblioteca** — Drop Biblioteca→pad; menu direito; meia-aba (nome, modo, loop); atribuir da biblioteca / importar / limpar; `loop` persistido.
   - Corrigido: 2026-12-16 · em validação

4. **Menu da biblioteca (gestão de ficheiros)** — Barra + menu de contexto unificados; importar pasta; substituir; copiar caminho; propriedades; lote apagar/duplicar; i18n. Atribuir a pad fica no #2.
   - Corrigido: 2026-12-16 · validado: 2026-12-16

1. **Drag biblioteca → lista de cues** — Opção B: criar entre linhas/vazio; atribuir sobre a linha (highlight).
   - Corrigido: 2026-12-15 · validado: 2026-12-16

12. **Nova cue — tooltips** — Tooltips pt-PT em cada item do menu «Nova cue».
   - Corrigido: 2026-12-15 · validado: 2026-12-16

8. **Definições responsivas (abas em linha)** — Abas horizontais Geral · Áudio · Remoto · Atalhos · MIDI · Sync.
   - Corrigido: 2026-12-15 · validado: 2026-12-16

10. **Tom de teste — mais fontes** — Seno/rosa/white; Soundcheck CueDeck sequencial L/R.
   - Corrigido: 2026-12-15 · validado: 2026-12-16

13. **Números das cues após reordenar** — `renumberCuesSequential` após move; Ctrl+R.
   - Corrigido: 2026-12-15 · validado: 2026-12-16

17. **IN/OUT como limite de reprodução** — Décimos + `PlayRegionLimits`.
   - Corrigido: 2026-12-16 · validado: 2026-12-16

18. **Prefetch «pronta para GO»** — Removido da UI; prefetch silencioso.
   - Corrigido: 2026-12-16 · validado: 2026-12-16

19. **IN/OUT / reprodução** — Persistência, EOF, stall MP3.
   - Corrigido: 2026-12-16 · validado: 2026-12-16

20. **Entrada GO/Continue/Follow** — Semântica de entrada na cue seguinte.
   - Corrigido: 2026-12-16 · validado: 2026-12-16

21. **Entrada TIME** — Continue com atraso `entryDelaySec`.
   - Corrigido: 2026-12-16 · validado: 2026-12-16

15. **«Repetir região»** — Rótulo **Loop**.
   - Corrigido: 2026-12-16

16. **Modo de ENTRADA da cue** — GO / Follow / Continue / TIME.
   - Corrigido: 2026-12-15 (TIME: 2026-12-16)

6. **Cues — menu, estados e editor de áudio** — Detalhes da cue, playhead, Analisar, etc.
   - Corrigido: 2026-12-15

7. **Cor de cue (linha completa)** — Barra + fundo tintado.
   - Corrigido: 2026-12-15

11. **Definições — estilos, organização e sync** — Cores por aba; Sync informativo.
   - Corrigido: 2026-12-15

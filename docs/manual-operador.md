# Manual do operador — CueDeck (rascunho overnight)

Versão alinhada ao HEAD `d7a9e54`. Este texto não certifica hardware.

## Arranque

1. Compile Release ou use o pacote portátil (`scripts/Package-CueDeckPortable.ps1`).
2. Abra `CueDeck.exe`. O projecto demo carrega sem autoplay.
3. Vá a **Configurações → Áudio** e corrija o Preflight (faixa não modal).

## Transporte

- **GO** dispara a cue em standby.
- **Stop / Pause / Panic** seguem a barra de transporte. Depois de Panic é preciso **Rearmar**.
- Teclado: atalhos de GO conforme a pesquisa de teclado; MIDI Note On 36=GO (mapa de fábrica).

## MIDI

- Escolha a **entrada** e a **saída** nas Definições. A porta pedida não é trocada por outra em silêncio.
- **MIDI Learn**: escolha GO/Stop/Panic/Pause e prima uma nota ou CC. A pressão que ensina não dispara o comando. As ligações ficam em `midiBindings` no JSON.
- **Clock IN** mostra BPM estimado; **não comanda o áudio**.
- **Clock OUT** está desligado por omissão. Start → FA + F8; Continue → FB (sem zerar ticks); Stop → FC. Continua a **não sincronizar o PA**.
- Feedback do GO: Note On vel 1 + Off na saída escolhida; Thru desligado; eco recente é ignorado.

## Áudio e interfaces

- Pool de vozes de omissão: **16**. 128 só depois de perfil medido no PC/driver nomeados.
- Saída secundária (click) usa ASRC por ocupação + resample linear (≤2 frames/bloco). Overflow/underflow aparecem no estado e no Preflight.
- Se o PA perder o dispositivo, as vozes param, a gravação pára, e o Preflight bloqueia — sem fallback.

## Stems e plugins

- Modo de grupo **Stems** grava-se, mas o GO **não toca** até existir cursor único no motor.
- Plugins correm **em processo**. Um crash pode derrubar o áudio. Não há isolamento fora de processo.

## Gravação

- Grava só masters (PA por omissão). Não inclui preview nem click.

## Licença

AGPLv3 — ver `LICENSE` e `docs/licenses.md` no pacote portátil.

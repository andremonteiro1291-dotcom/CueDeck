# Limitações honestas — CueDeck

**Atualização Codex, 2026-11-12:** LTC/MTC desativados a pedido do utilizador; desenvolvimento suspenso até novo pedido. O ASRC parcial existente está ligado à saída secundária estéreo, sem certificação com duas interfaces. Cues suportam vários envios e configuração de nomes/dispositivo/canais em Saídas. As notas históricas abaixo devem ser lidas com estas atualizações.

Data: 2026-11-12 (overnight). Esta lista descreve o que **não** está feito ou certificado. Não é marketing.

## Áudio e desempenho

- Pool de vozes de omissão: **16**. A meta de 128 vozes / 32 masters @ 48 kHz buffer 256 **não** está medida neste PC como perfil publicado de show.
- Sem ASRC entre duas placas de áudio distintas.
- Sem isolamento OOP de VST; plugins de terceiros não são «à prova de crash».
- LTC OUT é fixture sintético (`renderLtcAudioFrame`); **não** há bus TC ligado a hardware nem certificação de LTC/MTC físico.
- Group **Stems**: sem cursor único no motor — o GO não toca (preflight avisa).

## Controlo

- MSC Sound: GO/STOP/RESUME + Q_number; Q_list só vazio ou `"1"`. Q_path / Lighting / All-types: reconhecidos e **recusados**. Sem multi-cue-list nem closed-loop.
- MMC: STOP/PAUSE/PLAY mínimos; PLAY = `resumeAll` (**não** é GO de cue). LOCATE / FF / Rewind / Record / Deferred Play: reconhecidos e **recusados**.
- OSC: stub «não implementado» — não há servidor de porto. Cues OscSend avançam sem rede.
- Stream Deck / Companion: só pesquisa; sem integração de produto.
- Snapshots: **só gains de bus**. Sem plugins, EQ, envios complexos nem estado de UI.
- Cues **Stop / Pause / Resume** na lista são **All** (todas as vozes), não stop por cue alvo.

## Espetáculo / Windows

- Em Espetáculo, faders/mute/solo não marcam o projecto sujo; sync à saída do modo.
- MSI: `packaging/CueDeck.wxs` + script; **sem WiX no PATH → exit 2**, sem MSI inventado. Sem Authenticode neste marco.
- Pacote portátil em `dist/CueDeck-portable` é o caminho suportado para ensaio de software.

## O que os testes cobrem

- **39** CTests (smoke, scheduler, MSC, MMC, snapshots, path safety com rejeição de pasta-only/`..`, ClipRegion, EditDocument, TimecodeClock, diagnóstico LOCK fixture, cue_interaction, output_routing, main_component_check, pads_inspector, etc.) em Release MSVC x64.
- Não substituem ensaio com interface de áudio real, consola MSC real, nem carga de 4 h.

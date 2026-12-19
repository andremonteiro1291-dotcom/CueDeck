# Manual do operador — CueDeck

## Operação de cues — revisão do layout

- **Clique numa linha, incluindo o número:** seleciona para edição; não prepara nem reproduz. O fundo ciano discreto marca a seleção.
- **Preparar GO** ou **Enter na lista:** define a próxima cue, marcada por um ponto âmbar. **GO/Espaço:** dispara essa cue. **Reproduzir:** dispara diretamente a seleção.
- **Nova cue** cria; **Editar...** reúne Renomear, Duplicar, Mover e Eliminar. **F2** renomeia a seleção. A pesquisa não prepara cues.
- No inspetor, escolha **Geral**, **Áudio**, **Saídas** ou **Notas**. Os campos confirmam a edição ao perder foco.
- **Painéis** mostra/oculta Biblioteca, Mixer, Inspetor e Em reprodução. **Repor layout** regressa à lista com inspetor. O novo layout substitui a disposição anterior na primeira utilização.
- Alterar ou reordenar cues preserva seleção e cue preparada pelos respetivos IDs. A seleção mantém-se ao avançar o GO.


## Controlos atualizados — 12/11/2026

- **Biblioteca:** barra **Importar…** / **Pasta…** (recursivo) / Renomear / Duplicar / Apagar / Revelar / **⋯** (nova cue, atribuir, copiar caminho, substituir, propriedades). Clique direito na linha com as mesmas acções. Faixa de propriedades sob a pesquisa (duração, canais, Hz, tamanho). Arrastar ficheiros para a lista também importa. Em Espetáculo a edição fica bloqueada.
- Na lista, use **Nova cue**, **Renomear**, **Duplicar**, **Reproduzir**, **Pausar / Retomar**, **Parar** e **Repetir**. Reproduzir dispara a cue selecionada; GO dispara a cue preparada.
- **Repetir** altera a região da cue; em Espetáculo atua apenas nas instâncias em reprodução. **Parar** atua na cue selecionada; **Parar tudo** atua no transporte global.
- Use **Biblioteca**, **Inspetor**, **Mixer** e **Em reprodução** para mostrar/ocultar painéis. Arraste as divisórias da biblioteca, inspetor e mixer. O layout fica guardado nesta máquina ao fechar a aplicação.
- **Em reprodução** mostra todas as instâncias, incluindo pausadas, com scroll e tempos relativos à região. A cue preparada aparece separadamente no transporte.
- **Onde configurar o quê:** **Geral** (projecto/export/snapshots) · **Áudio** (dispositivos, sample rate, buffer, preflight check, gravação) · **MIDI** · **Remoto** (HTTP/QR) · **Sync** (timecode) · **Mixer** (gains + inserts VST3) · **Saídas** (patch master→canais). Sem duplicar a mesma definição em dois sítios.
- Em **Saídas**, seleccione o master, altere o nome, escolha o endpoint/canais E/D e clique em **Aplicar saída**. Os dispositivos abrem-se em **Configurações → Áudio**. Canais começam em 1. Alterar canais pode reiniciar o dispositivo e interromper áudio em Preparação/Ensaio.
- No inspetor, marque várias **Saídas da cue** e ajuste o nível de cada envio em dB. Os níveis aplicam-se no próximo disparo; o ganho geral desloca os envios preservando as diferenças. Tudo fica no projeto. Dispositivos indisponíveis bloqueiam o disparo sem escolher outro automaticamente.
- **LTC/MTC desativados** até novo pedido: mensagens MTC ignoradas e cues Timecode bloqueadas. O controlo MIDI normal mantém-se disponível.

## Notas anteriores

Versão alinhada ao build overnight. Este texto não certifica hardware.

## Arranque

1. Compile Release, gere o MSI (`Package-CueDeckPortable.ps1` + `Build-CueDeckMsi.ps1`) ou use o pacote portátil.
2. Abra `CueDeck.exe`. Aparece o ecrã de boas-vindas: **Abrir recente**, **Abrir outro projecto…**, **Novo projecto** ou **Modelo (demo)** (sem autoplay).
3. Vá a **Configurações** (separadores **Geral · Áudio · MIDI · Remoto · Sync**) e corrija o **Preflight check** em **Áudio**.
4. Ao fechar a janela: diálogo **Sair do CueDeck** com **Guardar**, **Não guardar**, **Fechar mesmo** ou **Cancelar**.

## Arranque após falha

- Se a sessão anterior não fechou limpo, aparece um aviso. O projecto **não** retoma som automaticamente.

## Guardar e recuperar

- **Guardar** escreve o JSON de forma atómica e mantém backups rotativos `.bak1`–`.bak3` junto do ficheiro.
- **Reabrir** carrega o projecto parado (sem autoplay). Se o ficheiro principal falhar, tenta o backup mais recente.
- **Configurações → Geral**: projectos recentes nesta máquina; **Exportar diagnóstico** escreve um `.md` em Documentos/CueDeck (sem telemetria); **Religar media…** pede uma pasta (Cancelar = só `assets/demo`) e procura pelo **mesmo nome de ficheiro** — sem fallback «parecido» (bloqueado em Espetáculo). Caminhos de media têm de ser **relativos ao projecto**, sem `..`, sem absolutos e sem pasta só com barra final (`assets/demo/` é rejeitado).

## Modo Espetáculo

- Em **Espetáculo** não se substituem ficheiros de media nem se alteram dispositivos de áudio/MIDI ou o buffer.
- Em **Espetáculo** o Windows evita suspensão/ecrã off (`SetThreadExecutionState`); ao sair do modo liberta-se.
- Faders e transporte (GO / Stop / Pause / Panic) continuam disponíveis.

## Transporte

- **GO** dispara a cue em standby.
- **Stop** pára vozes/Wait (não é PANIC). **Pause** pausa as vozes activas sem avançar a standby. **Panic** exige **Rearmar** (R) antes do GO.
- O fade do **Stop All** configura-se em Configurações → Áudio (`stopAllFadeSec`, omissão 100 ms).
- Teclado: Space = GO (sem modificadores; uma descida); Escape = Panic; Ctrl+Space = Pause; Ctrl+. = Stop; com PANIC activo, R = Rearmar (nunca é GO). MIDI Note On 36=GO (mapa de fábrica).
- **Wait activa**: a barra de transporte mostra o countdown (amostras do motor → UI). O AutoFollow continua a ser o motor, não o timer da interface.
- **Vistas**: Ctrl+1 Cues · Ctrl+2 Pads · Ctrl+3 Timeline · Ctrl+4 Mixer · Ctrl+5 Routing · Ctrl+6 Configurações.
- **Timeline**: editor não destrutivo; neste marco só **Dividir** no playhead está activo. Cortar / Silêncio / Normalizar / Exportar / Pré-escuta ainda não. Em Espetáculo a edição fica bloqueada.
- A lista de cues faz scroll automático para a standby quando esta muda (GO / autofollow / MSC), respeitando o filtro.
- **Filtrar lista**: Ctrl+F na vista de cues; Esc limpa o filtro. A standby e o GO continuam a usar o índice real do projecto. Enter com número exacto (ex. `01`) selecciona e arma a standby.
- **Ir à standby**: Ctrl+J (ou Ctrl+Home) na lista; se o filtro a esconder, limpa o filtro.
- **Entrar em Espetáculo**: corre preflight e mostra o resumo na barra de estado (bloqueios/avisos). Autosave desligado. Avisos visuais no Mixer (faders ao vivo), Routing (bloqueado), Inspector/Pads/Configurações (edição limitada / Aplicar bloqueado).
- **OSC** ainda **não** está implementado (aviso nas Configurações): sem servidor de porto; cues **OscSend** avançam na lista **sem** enviar rede.

## MIDI

- Escolha a **entrada** e a **saída** nas Configurações. A porta pedida não é trocada por outra em silêncio.
- **MIDI Learn**: escolha GO/Stop/Panic/Pause/Armar standby e prima uma nota (ou CC, excepto Armar standby). A pressão que ensina não dispara o comando. As ligações ficam em `midiBindings` no JSON.
- **Clock IN** mostra BPM estimado; **não comanda o áudio**.
- **Clock OUT** está desligado por omissão. Start → FA + F8; Continue → FB (sem zerar ticks); Stop → FC. Continua a **não sincronizar o PA**.
- Feedback do GO: Note On vel 1 + Off na saída escolhida; Thru desligado; eco recente é ignorado.
- **MSC Sound** (SysEx `F0 7F … 02 10`): GO / STOP / RESUME sintético; GO com `Q_number` ASCII arma a cue cujo número coincide e dispara. Lighting / All-types / `Q_path` / listas ≠ `1` são reconhecidos e recusados. Sem certificação de hardware.
- Cue **Timecode**: tipo `Timecode` com `mediaPath` `HH:MM:SS:FF` posiciona o TC interno (sem lock de hardware). A barra mostra «TC interno · sem lock HW» até `setFromLtcFrame` (fixture); tick interno **não** inventa LOCK.
- Cue **Snapshot/Recall**: `mediaPath` = id ou nome do snapshot; aplica **só gains de bus** (sem plugins nesta fase).
- **Capturar snapshot**: Configurações → Geral → «Capturar snapshot (gains)» grava os gains actuais dos buses (bloqueado em Espetáculo).
- Em **Espetáculo**: Delete/renomear/cor/grupos/região/duração/saída/timeline/snapshots/dispositivos/media bloqueados. Faders/mute/solo ao vivo e transporte continuam **sem** marcar o projecto sujo. Autosave em background **não corre**. Ao sair de Espetáculo, gains/mute/solo vivos dos buses são gravados no projecto.
- O título da janela mostra o nome do projecto, `*` se houver alterações por guardar, e «Espetáculo» no modo ao vivo.
- Em **Ensaio**: clicar numa cue da lista arma a standby nessa linha (salto de secção sem gravar o projecto).
- **Duplicar cue**: Ctrl+D na lista (bloqueado em Espetáculo).
- **Nova cue Áudio**: Ctrl+N (vazia; atribuir media depois; bloqueado em Espetáculo).
- **Nova Wait**: Ctrl+W (1 s, AutoContinue; bloqueado em Espetáculo).
- **Reordenar cues**: Alt+↑ / Alt+↓ (bloqueado em Espetáculo).
- **Novo Marcador**: Ctrl+M (bloqueado em Espetáculo).
- **Ciclar entrada**: Ctrl+T (GO → Continue → Follow → TIME → GO; bloqueado em Espetáculo).
- **Renumerar 01…N**: Ctrl+R pela ordem da lista (útil após Alt+↑/↓; bloqueado em Espetáculo). Cuidado: altera números usados por MSC Q_number.
- **Novo Grupo**: Ctrl+G (Parallel vazio; filhos no inspector; bloqueado em Espetáculo).
- **Nova Playlist**: Ctrl+L (vazia; itens no inspector; bloqueado em Espetáculo).
- **Modo do Group**: Ctrl+Shift+G alterna Parallel ↔ Sequential (nunca Stems; bloqueado em Espetáculo).
- **Acrescentar ao grupo**: Ctrl+Shift+A — a última cue Áudio/Wait/… clicada (candidato) entra no Group/Playlist seleccionado.
- **Remover do grupo**: Ctrl+Shift+X — o candidato sai do Group/Playlist seleccionado (a cue permanece na lista). No inspector, cada membro tem Remover e setas para reordenar.
- **Número da cue**: campo Nº no inspector (MSC Q_number). Preflight avisa números repetidos. Bloqueado em Espetáculo.
- **Cor na lista**: paleta no inspector (barra colorida na lista de cues). Bloqueado em Espetáculo.
- **Notas**: campo no inspector (persistido no JSON; não afecta o GO). Incluídas no filtro Ctrl+F e na folha TSV. Bloqueado em Espetáculo.
- **Stop All / Pause All / Resume All**: Ctrl+Shift+K · Ctrl+Alt+P · Ctrl+Shift+U — cues de transporte que actuam em **todas** as vozes (não é stop por cue). Bloqueado em Espetáculo.
- **Nova Snapshot**: Ctrl+Shift+S (liga ao último snapshot capturado, se existir).
- **Nova Fade**: Ctrl+Shift+F (PA −6 dB / 1 s).
- **Nova MidiSend**: Ctrl+Shift+M (note/36/1/100). mediaPath: `note`, `noteoff`, `cc`, `pc`, `pb`, `cp` (channel pressure), `kp` (poly aftertouch).
- **Nova Timecode**: Ctrl+Shift+C (01:00:00:00).
- **Snapshots**: Configurações → Capturar / Remover último (só gains de bus; bloqueado em Espetáculo). Se a cue seleccionada for Snapshot sem alvo, a captura preenche o mediaPath.
- Cue **Fade**: `busSends[0].busId` + `gainDb` alvo; `fadeSec`/`fadeOutSec` = duração da rampa linear (0 = instantâneo). Não grava o projecto.
- Cue **MidiSend**: tipo `MidiSend` com `mediaPath` `note/N/ch/vel` ou `cc/N/ch/val` na saída MIDI escolhida.

## Sincronização

- MTC/LTC IN sintético actualiza o TimecodeClock. Sem hardware físico neste marco.
- **Perda do relógio** (timeout ~1 s sem frames externos): política **Continuar interno** (omissão) ou **Parar tudo (StopAll)**. A política fica no JSON (`primaryClockLossPolicy`).

## Áudio e interfaces

- Pool de vozes de omissão: **16**. 128 só depois de perfil medido no PC/driver nomeados.
- Autosave a cada ~30 s se o projecto estiver modificado (mesma escrita atómica + backups).
- Saída secundária (click) usa ASRC por ocupação + resample linear (≤2 frames/bloco). Overflow/underflow aparecem no estado e no Preflight.
- Se o PA perder o dispositivo, as vozes param, a gravação pára, e o Preflight bloqueia — sem fallback.

## Stems e VST3 (host)

- Modo de grupo **Stems** grava-se, mas o GO **não toca** até existir cursor único no motor.
- Inserts VST3 correm **no host em processo** (`IComponent` / `IAudioProcessor`). Um crash pode derrubar o áudio. Não há isolamento fora de processo (`IConnectionPoint` OOP pendente).
- **Preflight check** (Definições → Áudio) é verificação de arranque da app — não faz parte da API VST3.

## Gravação

- Grava só masters (PA por omissão). Não inclui preview nem click.

## Instalador

- O artefacto de instalação recomendado nas Releases é o **MSI** (atualização in-app).
- O folder/zip portátil continua disponível como alternativa manual.
- `packaging/CueDeck.wxs` + `scripts/Build-CueDeckMsi.ps1` geram MSI com WiX no PATH. Sem WiX → saída 2. Sem assinatura Authenticode neste marco.

## Ficheiro

- **Fechar a aplicação**: se o projecto estiver por guardar, aparece um diálogo «Sair» / «Cancelar» (não modal sobre o GO em Espetáculo — só ao pedir saída). Em Espetáculo, preferir Guardar antes.
- **Guardar**: escreve o projecto actual (atómico + backups). Atalho Ctrl+S (sem Shift — Ctrl+Shift+S é Snapshot).
- **Guardar como…**: escolhe um `.json` novo; passa a ser o projecto actual (bloqueado em Espetáculo).
- **Reabrir**: escolhe um `.json` existente (Ctrl+O; bloqueado em Espetáculo). Recentes em Configurações.
- **Carregar demo** / **Projecto vazio**: Configurações → Geral (sem autoplay; use Guardar como…). Vazio = só buses/routing.
- **Exportar folha de cues**: Configurações → Geral ou Ctrl+E — TSV (Nº, Tipo, Nome, Cor, Notas, Transição, Duração, Media) em Documentos/CueDeck e na área de transferência (não substitui o `.json`).
- **Exportar mapa MIDI**: Configurações → Geral — TSV das ligações note/cc/armStandby actuais (inclui Learn) + área de transferência.
- **Exportar diagnóstico**: Configurações → Geral ou Ctrl+Shift+D — Markdown local em Documentos/CueDeck (sem telemetria).
- **Preflight check**: Ctrl+P abre Configurações → **Áudio** com o painel expandido e actualiza o resumo na barra de estado. **Ir à 1.ª cue** salta para a primeira cue referida num aviso (media em falta, sem nome, Snapshot, etc.).
- **Copiar caminho do projecto**: Configurações → Geral — caminho absoluto do `.json` actual para a área de transferência.
- **Restaurar backup .bak**: Configurações → Geral — carrega `.bak1`–`.bak3` mais recente junto do projecto (sem autoplay; bloqueado em Espetáculo).

## Controlo remoto (HTTP local)

- Em **Definições → Remoto**, ligue o servidor, escolha o IP da rede técnica e abra o URL/QR no telemóvel ou tablet (mesma LAN). O link inclui um **token secreto**; regenerar o link invalida o anterior.
- A página mostra **Operação** (próxima cue, GO, pausa/retoma selectiva, parar tudo, vozes), **Cues** (lista completa; toque só selecciona; **Preparar** arma a standby) e **Mixer** (faders bloqueados até desbloqueio explícito; ganho altera o projecto).
- O áudio continua no PC. Sem ligação Wi-Fi, a UI congela o último estado e bloqueia comandos — **não** afirma que o áudio parou. Use o PC se precisar de actuar.
- Utilize apenas em **rede técnica isolada**. O HTTP local não cifra o tráfego. Não partilhe o QR em redes públicas.

## Limitações

Lista honesta (o que falta / o que não está certificado): `docs/limitacoes.md`.

## Licença

AGPLv3 — ver `LICENSE` e `docs/licenses.md` no pacote portátil.



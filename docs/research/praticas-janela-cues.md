# Práticas da janela de cues

Data: 2026-11-12

Consulta para a janela de cues do CueDeck. Este texto não altera código da aplicação. Descreve comportamento e aponta documentação pública. Não copia a interface do QLab nem código de terceiros.

As decisões são **adoptar**, **adaptar** ou **rejeitar**. Onde o contrato actual do CueDeck diz outra coisa, a decisão desta página é a que a equipa deve seguir.

Fontes lidas nesta data: documentação pública do QLab 5, documentação e cabeçalhos do JUCE 9.0.5 (`d60b7a78030661574a615b586d9325ba7a7fa7dd`, o pin já registado em `docs/research.md`), a página do MultiPlay, e os repositórios citados na secção 5. O corpo de `AudioTransportSource::setPosition` foi lido no ficheiro desse commit.

## 1. Um ficheiro, ficheiro em falta, GO só na standby

### O que está documentado

No QLab 5, uma Audio cue tem de ter um file target, e uma cue que exige alvo só pode ter um alvo de cada vez. Sem alvo, a cue não funciona. Há várias formas de o atribuir (botão na coluna Target, atalho, campo do inspector, arrastar do Finder); se o ficheiro for apagado ou for para o Lixo, a cue parte.

A mesma página de Audio cues separa avisos. «No audio file selected»: a cue não tem alvo. «Missing audio file»: tinha um caminho, mas o ficheiro já não está (por exemplo um disco que saiu). Há ainda avisos para ficheiro no Lixo e para falta de permissão de leitura. Na lista, um X vermelho na coluna de estado significa cue partida, que não pode ser reproduzida.

O GO e a selecção são coisas diferentes. O botão GO arranca a cue que está no mostrador de standby. Essa cue é a do playhead da lista activa. A selecção é o realce da linha, usado pelo inspector. Com «Lock playhead to selection» desligado, playhead e selecção movem-se em separado: dá para editar uma cue enquanto outra está em standby. Clicar na coluna de estado de uma cue que não está em standby muda o playhead para essa cue e passa a ser ela a standby. Esse clique, na página do workspace, muda a standby; quem arranca a cue é o GO.

Um GO também pode arrancar a sequência já ligada a essa cue por auto-continue ou auto-follow. O playhead vai então para a primeira cue a seguir à sequência. Isso continua a ser um único GO sobre a cue que estava em standby, mais o que essa cue tem programado. Não é um GO sobre a linha que por acaso está seleccionada para edição.

Páginas: [Audio cues](https://qlab.app/docs/v5/audio/audio-cues/), [Cues](https://qlab.app/docs/v5/fundamentals/cues/), [Workspace](https://qlab.app/docs/v5/fundamentals/workspace/), [Workspace Settings](https://qlab.app/docs/v5/fundamentals/workspace-settings/), [Cue Sequences](https://qlab.app/docs/v5/fundamentals/cue-sequences/).

No CueDeck, `docs/contracts/commands.md` ainda diz que `Go` dispara a cue seleccionada e que `SelectCue` não reproduz. `CueScheduler::go()` está comentado no mesmo sentido: dispara a seleccionada e avança a selecção. Não há standby separada. `PlayRequest` leva caminho, ganho e um fade, e não leva início, fim, loop nem transição.

### Decisão: adaptar

Adoptar a regra de palco, com vocabulário e gestos do CueDeck:

- Cada cue de áudio tem um único caminho. Atribuir outro ficheiro substitui esse caminho.
- Dois estados visíveis na linha da cue. **Sem ficheiro:** não há caminho. **Ficheiro em falta:** há caminho gravado e o ficheiro não está disponível. Nos dois casos o GO não emite áudio dessa cue e a standby não avança, para a falha ficar à vista.
- A standby e a selecção estão sempre separadas. Não há opção de as prender. O clique na linha selecciona, para o inspector e para atribuir média. A standby só muda por um gesto próprio na coluna de standby, ou porque um GO válido a avançou.
- O GO dispara a cue em standby. Se essa cue tiver auto-continua ou auto-segue, esse mesmo GO inclui a sequência definida na secção 3, e a standby passa para a primeira cue depois da sequência. Com transição manual, a standby passa à cue seguinte.

Rejeitar neste passo a interface do QLab: moldura verde ou vermelha do botão, cinco gestos de atribuição, arrastar a partir do Finder como caminho principal, X e ícones de estado, separador de avisos, ferramenta de repor caminhos, e os avisos distintos de Lixo e de permissões. Ficheiro ilegível ou ausente cai no estado «ficheiro em falta». Rejeitar também o intervalo de double-GO com moldura vermelha. Mantém-se a regra já escrita nos comandos: uma pressão é um GO, e a repetição automática do teclado não conta como outro GO.

## 2. Lista de média ao lado da lista de cues

### O que está documentado

O QLab 5 não descreve uma biblioteca pesquisável ao lado da lista de cues. O alvo entra pelos gestos da secção 1. Seleccionar uma cue não é o GO. Há um preview à parte, que toca a cue sem avançar o playhead e sem disparar auto-follow nem auto-continue.

A página pública do MultiPlay descreve tipos de cue, ligações entre cues e um preview para outra saída. Não descreve uma lista de ficheiros pesquisável cujo clique não toca e cuja atribuição é uma acção à parte. Continua só como referência de uso, sem código, como já está em `docs/research.md`. Página: [MultiPlay](https://www.da-share.com/software/multiplay/).

O contrato de comandos já separa `SelectCue` de `PlayCue`. O painel de biblioteca do CueDeck está declarado assim: a lista filtra por nome, o clique selecciona e não reproduz, e o botão de atribuir entrega o caminho da linha escolhida.

### Decisão: adoptar

A janela fica com a lista de cues e, ao lado, a biblioteca de ficheiros do projecto.

- A caixa de pesquisa reduz a lista pelo nome do ficheiro. Pesquisa vazia mostra a biblioteca inteira.
- Clicar numa linha de média só a selecciona. Não toca, não move a standby e não muda o alvo de nenhuma cue.
- A acção explícita «Atribuir à cue» grava esse ficheiro como único alvo da cue **seleccionada** (a do inspector). Não grava na cue que está só em standby. Assim dá para preparar uma cue mais à frente enquanto outra espera o GO.
- Largar um ficheiro no inspector, se a janela já o aceitar, é outra acção explícita de atribuição sobre a cue seleccionada. Também não toca.

Rejeitar o preview do QLab e o preview do MultiPlay como efeito de seleccionar uma linha desta lista.

## 3. Campos que o operador espera no inspector

Os nomes são o comportamento do CueDeck. Os campos já existem no modelo da cue (`startSec`, `endSec`, `fadeInSec`, `fadeOutSec`, `loop`, `transition`). Esta secção fixa o que significam.

O QLab 5, no separador Time & Loops, trata o início e o fim como instantes dentro do ficheiro. O início parte de `00:00.000`. O fim parte do último instante do ficheiro. O play count parte de 1; «Infinite loop» repete o ficheiro sem fim. O volume ao longo da cue é uma curva integrada, não dois tempos de fade. Slices, rate e pitch estão na mesma página e ficam de fora.

A continuação está no inspector e nas cue sequences. «Do not continue»: arrancar a cue não arranca outra. «Auto-continue»: arrancar a cue arranca também a seguinte, depois do post-wait; com post-wait zero, as duas arrancam juntas. «Auto-follow»: a seguinte arranca quando a primeira conclui a acção. O post-wait mostrado no auto-follow é só um lembrete da duração e não se edita. Um GO sobre uma sequência toca a sequência como foi programada e o playhead salta para a primeira cue a seguir.

Páginas: [Audio cues](https://qlab.app/docs/v5/audio/audio-cues/), [Inspector](https://qlab.app/docs/v5/fundamentals/inspector/), [Cue Sequences](https://qlab.app/docs/v5/fundamentals/cue-sequences/).

O README do QPlayer, referência nova da secção 5, nomeia fade in e fade out entre as capacidades do leitor de cues em Windows. Não se usa o código.

### Decisão: adaptar

| Campo | Comportamento no CueDeck |
|---|---|
| Início | Segundos no ficheiro onde a cue começa a ler. Por omissão, 0. |
| Fim | Segundos no ficheiro onde a passagem acaba. 0 significa «até ao fim do ficheiro», como o inspector já declara. Um fim maior que o início é o ponto de saída. Fim menor ou igual ao início, quando o fim não é 0, deixa a cue sem áudio no GO. |
| Fade-in | Uma vez, no arranque: o ganho sobe do silêncio até ao ganho da cue durante `fadeInSec`, a partir do início. 0 entra já no ganho da cue. |
| Fade-out | Sem loop, desce até ao silêncio de modo a chegar a zero no fim da região. Com loop, as voltas não levam fade no ponto de costura; `fadeOutSec` aplica-se quando a cue é parada com fade (Stop). Panic continua a ser silêncio imediato, como no contrato de comandos. 0 não cria rampa. |
| Loop | Desligado: uma passagem da região. Ligado: ao chegar ao fim, volta ao início e segue em ganho cheio até Stop ou Panic. |
| Transição | Três valores, rótulos já usados no inspector. |

Transições:

- **Manual** (`Manual`). Corresponde a «Do not continue». Arrancar esta cue não arranca a seguinte. No GO, a standby avança uma cue e fica à espera de outro GO.
- **Auto-continua** (`AutoContinue`). A cue seguinte arranca no mesmo instante em que esta arranca. Não há campo de post-wait: só o caso do QLab em que a espera é zero.
- **Auto-segue** (`AutoFollow`). A cue seguinte arranca quando esta chega ao fim da região por si. Exige loop desligado. Stop e Panic não contam como conclusão. Com loop ligado a acção não acaba sozinha, portanto o auto-segue não dispara.

Numa cadeia, um GO trata a sequência e deixa a standby na primeira cue que já não pertence a essa cadeia. Auto-continua entra na cadeia porque arranca já. Auto-segue entra na cadeia porque está programado para arrancar quando a anterior concluir, ainda que o som venha depois. A cue seguinte com transição manual já não entra: é aí que a standby fica.

Se a soma fade-in mais fade-out for maior que a região, as duas rampas encontram-se dentro da região: o fade-in começa no início e o fade-out acaba no fim. Nenhuma passa para fora da região.

Rejeitar neste inspector: curva integrada, slices, play count finito, rate, pitch, devamp, pre-wait, post-wait, e grupos em modo timeline.

## 4. JUCE: acentos e início a meio do ficheiro

O projecto compila em C++20 (`CMAKE_CXX_STANDARD 20` no `CMakeLists.txt`).

### Texto

No cabeçalho do pin 9.0.5, `String(const char*)` cria a string a partir de texto ASCII terminado em zero. Caracteres com valor acima de 127 não são aceites: disparam uma asserção, porque a classe não sabe se aqueles bytes são UTF-8, ASCII ou uma página de códigos local. O mesmo cabeçalho manda construir texto estendido com `String(CharPointer_UTF8(...))`. Na sobrecarga com tamanho máximo, diz que em C++20 também se pode passar uma string `char8_t` para marcar UTF-8. O construtor `String(const char8_t*)` existe nesse cabeçalho quando `__cpp_char8_t` está definido, com o comentário «Creates a string from a char8_t character string».

A referência gerada repete os três construtores: `String(const char*)` como texto ASCII, `String(const char8_t*)` como `char8_t`, e `String(CharPointer_UTF8)` como UTF-8.

O artigo da JUCE de 2024-04-19 mostra a mesma asserção e, para C++20, a construção `juce::String` directamente a partir de um literal `u8"..."`, cujo tipo é `const char8_t*`. Em C++17 esse literal ainda era `const char*`; não é o caso deste projecto.

Cabeçalho: [juce_String.h no commit pinado](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_core/text/juce_String.h). Referência: [juce::String](https://docs.juce.com/master/classjuce_1_1String.html). Artigo: [Unicode Literals](https://juce.com/blog/tech-deep-dive-unicode-literals/).

O CueDeck já tem `cuedeck::u8s(const char8_t*)` em `src/app/Utf8.h`, que devolve `juce::String` construída com esse ponteiro. O inspector já o usa em «Transição».

### Posição

`AudioTransportSource::setPosition(double newPosition)` muda a posição de leitura. O parâmetro é em segundos. A próxima chamada a `getNextAudioBlock()` lê a partir desse tempo.

No `.cpp` do mesmo commit, o método só chama `setNextReadPosition` quando `sampleRate > 0.0`, com a posição em amostras `newPosition * sampleRate`. Com sample rate ainda a zero, a chamada não move a leitura. O comentário de `setSource` no cabeçalho diz que trocar a fonte pára a reprodução e repõe a posição em 0. A posição de início tem de ser aplicada depois de a fonte estar preparada e de o transporte ter sample rate.

`setPosition` coloca o início. Não define o fim, o fade nem o loop da região. A página da classe lista `setLooping` herdado como pedido para a fonte tocar em ciclo; o texto visto não descreve um ciclo entre dois instantes do ficheiro. O loop da secção 3 é regra do CueDeck, não esse flag.

Cabeçalho: [juce_AudioTransportSource.h no commit pinado](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_devices/sources/juce_AudioTransportSource.h). Implementação lida: [juce_AudioTransportSource.cpp no mesmo commit](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_devices/sources/juce_AudioTransportSource.cpp). Referência: [juce::AudioTransportSource](https://docs.juce.com/develop/classjuce_1_1AudioTransportSource.html).

### Decisão: adoptar

Qualquer rótulo da janela com acentos ou outro carácter fora do ASCII constrói-se com `String(const char8_t*)` — na prática `cuedeck::u8s(u8"...")` — ou com `CharPointer_UTF8` quando os bytes já chegam em `const char*`. Rejeitar `String(const char*)` e `String(const char*, size_t)` para esse texto.

O arranque a meio do ficheiro usa `setPosition` em segundos, depois de `setSource` e depois de o transporte ter sample rate. O fim da região, os fades e o loop ficam na voz do CueDeck, à volta dessa posição.

## 5. Projectos já listados e uma referência nova

Linhas já decididas em `docs/research.md` (2026-11-12). Não se reabrem aqui, e esta página não edita esse ficheiro.

| Projecto | URL | Papel já decidido | Nesta consulta |
|---|---|---|---|
| JUCE | https://github.com/juce-framework/JUCE | Integrar, 9.0.5 / `d60b7a78030661574a615b586d9325ba7a7fa7dd` | Fonte da secção 4. Cabeçalhos e `setPosition` lidos nesse commit. |
| MultiPlay | https://www.da-share.com/software/multiplay/ | Referência de uso, proprietário, sem código | Página relida. Não documenta a biblioteca pesquisável nem os seis campos do inspector. Continua só referência de uso. |
| Qtractor | https://github.com/rncbc/qtractor | Referência de uso, GPL, não é base Windows | Mantém-se a linha de `docs/research.md`. A licença não foi reaberta nesta consulta. |

### Referência acrescentada

**QPlayer** — [https://github.com/space928/QPlayer](https://github.com/space928/QPlayer).

Verificado em 2026-11-12 no branch `main`: o README descreve um leitor de cues para teatro, só Windows, com listas de cues, fade in e fade out, e reprodução por NAudio. O ficheiro [LICENSE](https://github.com/space928/QPlayer/blob/main/LICENSE) é a GNU General Public License version 3, 29 June 2007. Não se fixou commit, porque não se integra.

Decisão: **referência**. Serve para confirmar que fade-in e fade-out são vocabulário esperado num leitor de cues em Windows. Não entra no binário, não se copia código, e não substitui o JUCE.

Foi visto outro repositório com Windows e licença conferida, e não foi acrescentado, porque só cabia uma referência. [Inkue](https://github.com/FonograF/Inkue): o `LICENSE` no branch `master` é também a GNU GPL version 3; em `main` esse ficheiro não estava. O README descreve GO no playhead, fade-in/out, loop e auto-continue / auto-follow. Fica de fora desta lista.

Nenhum outro projecto foi acrescentado.

## Encaminhamento

Frontend: mostrar a standby à parte da linha seleccionada; o clique na lista só selecciona. Cada cue indica «sem ficheiro» ou «ficheiro em falta». A biblioteca pesquisa por nome; o clique não toca; «Atribuir à cue» substitui o único alvo da cue seleccionada. O inspector edita início, fim, fade-in, fade-out, loop e transição (Manual, Auto-continua, Auto-segue). Texto com acentos passa por `String(const char8_t*)` / `u8s`.

Backend: separar standby e selecção no scheduler e no contrato de `Go`. Um GO dispara a standby e a sequência já programada por auto-continua ou auto-segue, e deixa a standby na primeira cue a seguir a essa sequência. Sem alvo, ou com ficheiro ausente, não há áudio e a standby não avança. O início é `AudioTransportSource::setPosition` em segundos, depois de a fonte ter sample rate. Fade-in uma vez no arranque; fade-out no fim da região se não houver loop, ou no Stop se houver loop; Panic fica em silêncio imediato. Loop repete a região em ganho cheio. Manual não encadeia. Auto-continua arranca a seguinte no mesmo instante. Auto-segue só quando a acção acaba sozinha.

Tester: provar selecção sem som na lista de cues e na biblioteca; atribuir grava o alvo da cue seleccionada e não o da standby; ficheiro em falta visível e GO mudo sem avançar; com outra linha seleccionada, GO toca a standby; início a meio do ficheiro; fade-in, fade-out, loop e as três transições; «Transição» e os outros acentos aparecem inteiros.

Evaluator: confirmar que a janela não copia a interface do QLab, que não há código do QPlayer, que nenhum rótulo com acentos usa `String(const char*)`, e que `Go` já não dispara a cue só por estar seleccionada no inspector.

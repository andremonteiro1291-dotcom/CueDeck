# Práticas de duas interfaces de saída

Data: 2026-11-12

Consulta para o marco a seguir aos tipos de cue: abrir dois endpoints de saída e dizer o que não se pode prometer entre relógios independentes. Este texto não altera código. A secção 6 e a secção 17 de `docs/plans/Prompt_Cursor_Audio_Show_Windows.md` são a regra do produto. O ADR 0003 já recusa o fallback silencioso e não afirma sincronismo à amostra entre duas placas.

## Um gestor JUCE não são dois endpoints

`AudioDeviceManager` acompanha um dispositivo de áudio seleccionado e um callback contínuo. `getCurrentAudioDevice` devolve esse dispositivo. `initialise` abre o dispositivo gravado ou um de omissão. Se `selectDefaultDeviceOnFailure` for verdadeiro e o dispositivo do XML falhar, abre-se outro de omissão. Se for falso, não se abre nenhum. `setAudioDeviceSetup` muda o dispositivo actual ou as definições dele. Vários callbacks no mesmo gestor recebem o mesmo áudio e as saídas são somadas: isso não é uma segunda interface.

Páginas: [juce::AudioDeviceManager](https://docs.juce.com/master/classjuce_1_1AudioDeviceManager.html), [AudioDeviceSetup](https://docs.juce.com/develop/structjuce_1_1AudioDeviceManager_1_1AudioDeviceSetup.html).

No JUCE 9.0.5 pinado, os tipos WASAPI chamam-se `Windows Audio`, `Windows Audio (Low Latency Mode)` e `Windows Audio (Exclusive Mode)`. Só o modo partilhado pede ao Windows conversão automática de PCM. Nos outros, a lista de sample rates fica na intersecção do que a entrada e a saída aceitam. Ficheiro lido nesse commit: [juce_WASAPI_windows.cpp](https://github.com/juce-framework/JUCE/blob/d60b7a78030661574a615b586d9325ba7a7fa7dd/modules/juce_audio_devices/native/juce_WASAPI_windows.cpp). `createAudioIODeviceType_WASAPI` escolhe o modo: [juce::AudioIODeviceType](https://docs.juce.com/develop/classjuce_1_1AudioIODeviceType.html).

### Decisão: adaptar

Cada endpoint abre o seu dispositivo. Não se usa um `AudioDeviceManager` global como se tivesse duas saídas. `selectDefaultDeviceOnFailure` fica falso. Se o nome gravado não abrir, o erro volta e nenhum altifalante de omissão entra no lugar.

O identificador do endpoint é estável. A ordem da enumeração e um nome repetido não chegam para o reconhecer.

Rejeitar somar dois callbacks no mesmo gestor e chamar a isso duas interfaces. Rejeitar DirectSound como caminho deste marco. Dois drivers ASIO ao mesmo tempo não se prometem; a secção 17 só os admite se a combinação estiver comprovada.

## WASAPI partilhado e exclusivo

Em modo partilhado várias aplicações usam o endpoint e o motor do Windows mistura. O formato do cliente tem o mesmo número de canais e a mesma sample rate que o formato de mistura, ou um formato que o motor aceite. Em modo exclusivo a aplicação fica com o hardware, sem efeitos de sistema, e o formato tem de ser um que o dispositivo aceite. Exclusivo silencia os outros sons do sistema. A partir do Windows 10, o modo partilhado de período curto aproxima a latência do exclusivo sem tirar a mistura.

Páginas: [Device Formats](https://learn.microsoft.com/en-us/windows/win32/coreaudio/device-formats), [Exclusive-Mode Streams](https://learn.microsoft.com/en-us/windows/win32/coreaudio/exclusive-mode-streams), [AUDCLNT_SHAREMODE](https://learn.microsoft.com/en-us/windows/win32/api/audiosessiontypes/ne-audiosessiontypes-audclnt_sharemode).

`AUDCLNT_E_DEVICE_IN_USE` significa que o endpoint já está ocupado: ou já está em exclusivo, ou está partilhado e pediu-se exclusivo. `AUDCLNT_E_UNSUPPORTED_FORMAT` significa que o motor, no partilhado, ou o dispositivo, no exclusivo, não aceita o formato. Página: [IAudioClient3::InitializeSharedAudioStream](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient3-initializesharedaudiostream).

A página de exclusivo pede uma opção visível para voltar ao partilhado e recomenda largar o dispositivo quando a janela perde o foco. A secção 17 do prompt pede o contrário quanto ao foco: o espectáculo não larga os dispositivos por a janela deixar de estar à frente. O fallback para partilhado só existe por acção explícita.

### Decisão: adoptar

Partilhado abre no formato do endpoint. Exclusivo só abre um formato que o dispositivo tenha aceitado. Dispositivo ocupado ou formato recusado é erro nomeado, com o endpoint em silêncio. Não se muda sozinho para partilhado, para o outro endpoint, nem para os altifalantes do portátil. A passagem a partilhado é uma escolha do operador. Perder o foco não fecha o dispositivo.

O modo de baixa latência partilhada só se tenta se o endpoint o reportar. Se falhar, também não há troca silenciosa.

## O que acontece quando falta um

A secção 6 do prompt: silenciar só o endpoint afectado, manter o outro quando isso for possível, mostrar o erro, conservar o routing, e nunca escolher os altifalantes do portátil. Reconectar não volta a sair som sem rearme explícito. Se cair o relógio que o motor usa, a política já escolhida é parar tudo ou seguir com referência interna, e o ecrã diz qual foi.

### Decisão: adoptar

Abrir os dois é independente. Um a falhar não desfaz o que o outro já abriu e não reescreve o routing. O áudio desse endpoint fica em silêncio até um rearme depois de o dispositivo voltar.

## Relógios independentes

A secção 6 separa dois casos. Com relógio comum — uma interface com vários canais, ou dispositivos presos pelo hardware e vistos como um driver — o alinhamento à amostra é o que o hardware permitir. Com endpoints independentes, cada um tem o seu relógio. A correcção de deriva por resampling adaptativo não é sincronismo físico à amostra. Stems repartidos por esses endpoints não têm coerência de fase garantida. O timecode também não alinha os osciladores, secção 18.

O grafo renderiza-se uma vez por intervalo do relógio do motor. Cada endpoint consome o seu FIFO. Correr o motor outra vez dentro do callback do segundo dispositivo duplicaria cues e automações.

O desvio zero entre stems, no prompt, vale no mesmo domínio de relógio. Não se aplica a dois conversores com relógios soltos.

### Decisão: adoptar

Não se promete sincronismo à amostra nem fase absoluta entre dois relógios independentes. O ecrã diz essa limitação quando o PA e o click, ou dois stems, estão em endpoints sem relógio comum. O teste de alinhamento mede; não transforma a medida numa garantia.

Rejeitar apresentar a conversão automática do WASAPI partilhado como sincronismo entre duas placas. Essa conversão aproxima um fluxo do formato do seu endpoint.

## Encaminhamento

Backend: um dispositivo aberto por endpoint e `selectDefaultDeviceOnFailure` falso. Falha de um não escolhe os altifalantes nem o outro endpoint; o routing mantém-se e esse lado fica mudo até rearme. Partilhado usa o formato do endpoint; exclusivo só um formato aceite. `DEVICE_IN_USE` e `UNSUPPORTED_FORMAT` são erro. Um relógio de motor, dois FIFO. Sem promessa de amostra entre relógios independentes. Não fechar dispositivos por perda de foco.
Frontend: cada endpoint mostra backend, identificador estável e erro por nome. Não mostrar «a usar os altifalantes». Exclusivo avisa que cala o resto do sistema. A passagem a partilhado é um comando explícito. Com dois relógios independentes, mostrar que a fase não está garantida.
Tester: com dois endpoints, desligar um deixa o outro na rota gravada e não aparece som nos altifalantes do portátil. Exclusivo com formato recusado ou dispositivo ocupado não abre partilhado sozinho. Perder o foco não fecha a saída. Não há teste que exija alinhamento à amostra entre duas placas soltas.
Evaluator: confirmar que um `AudioDeviceManager` não foi tratado como duas saídas, que o fallback de omissão está falso, e que a conversão do WASAPI partilhado não foi descrita como sincronismo entre interfaces.

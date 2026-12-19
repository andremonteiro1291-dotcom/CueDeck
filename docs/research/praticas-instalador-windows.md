# Práticas do instalador Windows

Data: 2026-11-12

Consulta para empacotar o CueDeck Release em Windows sem instalar drivers em silêncio e sem prometer ASIO a quem não o tem. Este texto não altera código. A regra do produto está nas secções 17 e 26 de `docs/plans/Prompt_Cursor_Audio_Show_Windows.md`.

## O que o pacote leva

O binário Release x64, as DLLs do runtime MSVC que o linker pedir, e os assets de demonstração que o projecto demo usa. O JUCE 9.0.5, pinado por FetchContent, não exige um instalador próprio no PC do operador. Página: [JUCE CMake API](https://github.com/juce-framework/JUCE/blob/master/docs/CMake%20API.md).

O ASIO SDK não se redistribui como instalador de driver. A Steinberg licencia o SDK; o utilizador instala o driver da placa. Documentação pública: [ASIO SDK](https://www.steinberg.net/developers/). O CueDeck não baixa nem instala um driver ASIO sozinho.

### Decisão: adoptar

Pacote com o exe, as DLLs do runtime e os assets necessários. Rejeitar um setup que instale drivers de áudio. Rejeitar DirectX ou pacotes genéricos que o espectáculo não use.

## Assinatura e SmartScreen

O Windows mostra o SmartScreen quando o publicador não está na lista de confiança. A assinatura Authenticode com um certificado de código reduz esse atrito; não é obrigatória para um repositório privado de desenvolvimento. Página: [Authenticode](https://learn.microsoft.com/en-us/windows-hardware/drivers/install/authenticode).

### Decisão: adaptar

Em desenvolvimento privado, o pacote pode ir sem assinatura, com o aviso honestamente escrito. Antes de um load-in externo, a assinatura entra na lista do preflight, não como promessa automática deste marco.

## O que o instalador não faz

Não escolhe um dispositivo de áudio por omissão. Não altera o sample rate do sistema. Não regista VST3 no sítio do utilizador sem o operador o ver. Não reclama ASIO se o driver não existir. O primeiro arranque corre o preflight já descrito em `praticas-preflight-m7.md`.

### Decisão: adoptar

## Encaminhamento

Backend: alvo de empacotamento que copia o Release e o runtime; lista explícita do que entra. Sem instalador de driver. Sem fallback para DirectSound.
Frontend: o primeiro arranque mostra o preflight; se faltar assinatura num pacote assinado, o aviso é não modal.
Tester: instalar numa máquina limpa sem ASIO; o CueDeck abre em WASAPI ou falha com o nome do dispositivo, sem instalar nada. Desinstalar não deixa serviços de áudio.
Evaluator: confirmar que o pacote não afirma compatibilidade universal de drivers e que o ASIO não foi tratado como redistribuível.

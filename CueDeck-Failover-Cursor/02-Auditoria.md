# O que existe no GitHub e onde intervir

[main consultada · f8c55d8 · v0.9.3](https://github.com/andremonteiro1291-dotcom/CueDeck/commit/f8c55d8229b397e62810bd5cbc3ec5c1ae3e5af7). Leitura estática. As linhas referem-se a este commit. Verificar sempre HEAD e alterações locais antes de editar.

| Local | Evidência | Alteração necessária |
|---|---|---|
| src/ui/views/SettingsView.cpp L415 | Reserva TCP MVP, host e portas 17891/17892 | Manter alternativa IP e acrescentar descoberta e políticas |
| src/ui/MainComponent.cpp L282–293 e L1283–1292 | Botões espelham go, stop, panic. Assinatura por nome e contagem. Callback sem usar argumentos | Substituir espelho de botões por eventos validados e alvos estáveis |
| src/remote/RemoteFailoverTransport.cpp L80–166 e run | Heartbeat iniciado pelo principal, snapshot recebido só renova atividade, JSON multilinha separado por linha, escrita positiva aceite mesmo parcial | Testar TCP real, validar pares e aplicar snapshots |
| src/remote/RemoteFailoverSession.cpp | Envelope com sessão e sequência, tipos de pedido e ACK | Estender protocolo sem confundir tipo declarado com confirmação implementada |
| tests/unit/failover_event_test.cpp | Testa conversão de envelope e sequência | Adicionar testes entre processos e com falhas |
| src/app/AppSession.cpp L624–706 | saveProjectWithLibrary bloqueado em Espetáculo e pode alterar demoProject e mediaRoot | Extrair inventário puro para a réplica sem remover a proteção nem desviar o projeto aberto |
| src/persistence/ProjectStore.h L54 e L188 | CueDefinition e Project juntam dados do espetáculo e deviceSlots/buffer | Separar modelo replicável e perfil local na serialização |
| src/audio/PluginChain.cpp L27–36 | Já chama getStateInformation e setStateInformation | Reutilizar suporte existente com política por cadeia |
| src/audio/AudioEngine.h L247 | getVoiceSnapshots disponível | Conferir ID por instância, âncora temporal e latência |
| src/control/CommandDispatcher.cpp L786–798 | A saída anterior pode começar antes do sucesso de playAudio | Teste de regressão para GO inválido com áudio a decorrer |
| AGENTS.md e CMakePresets.json | Documentação e licenças obrigatórias, presets MSVC | Preservar regras de build e entrega |

## Fontes para a implementação

- [WinDNS e descoberta de serviços](https://learn.microsoft.com/en-us/windows/win32/api/windns/)
- [SPAKE2+ para emparelhamento por segredo curto](https://www.rfc-editor.org/info/rfc9383/)
- [Supervisão de processo no Windows](https://learn.microsoft.com/en-us/windows/win32/api/synchapi/nf-synchapi-waitforsingleobject)
- QLab e isolamento de controlo externo https://qlab.app/cookbook/main-or-backup/
- Exemplo de comutação física, apenas referência https://www.radialeng.com/product/SW8
- JUCE JSON https://docs.juce.com/develop/classjuce_1_1JSON.html
- Relógios e fórmulas de estimativa https://www.rfc-editor.org/rfc/rfc5905.html
- Windows QPC https://learn.microsoft.com/en-us/windows/win32/sysinfo/acquiring-high-resolution-time-stamps
- Schannel https://learn.microsoft.com/en-us/windows/win32/secauthn/performing-authentication-using-schannel
- Word clock https://docs.rme-audio.de/avbtool/021-12c_word_clock/

# Práticas MSI / WiX para o CueDeck

Data: 2026-11-12

Consulta para passar do folder portátil a um MSI. Base: `praticas-instalador-windows.md` e o prompt M7.

## Decisões

### Adoptar

- O pacote portátil permanece o artefacto overnight (`Package-CueDeckPortable.ps1`).
- `packaging/CueDeck.wxs` empacota o mesmo conteúdo (exe, LICENSE, manual, LEIA-ME) sem instalar drivers.
- `scripts/Build-CueDeckMsi.ps1` compila o `.wxs` só se `wix` ou `candle`/`light` existir no PATH.

### Adaptar

- WiX Toolset v3 (candle/light) ou v4+ (`wix build`) — o script detecta o que estiver instalado.
- Assinatura Authenticode fica fora do MSI de desenvolvimento privado.

### Rejeitar

- MSI que escolhe dispositivo de áudio, instala ASIO, ou regista VST3 em silêncio.
- Afirmar «instalador pronto» sem teste numa máquina limpa e sem WiX no PATH.
- Gerar um MSI vazio quando o WiX não existe (código de saída 2).

## Encaminhamento

QA: sem WiX → exit 2 + mensagem; com WiX → MSI em `dist/CueDeck-<versão>-x64.msi` (versão lida do `CMakeLists.txt`). Validar numa VM limpa antes de qualquer load-in.

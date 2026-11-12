# Práticas MSI / WiX para o CueDeck

Data: 2026-11-12

Consulta para passar do folder portátil a um MSI. Este texto não altera o instalador real. Base: `praticas-instalador-windows.md` e o prompt M7.

## Decisões

### Adoptar

- O pacote portátil permanece o artefacto overnight (`Package-CueDeckPortable.ps1`).
- Um MSI futuro empacota o mesmo conteúdo (exe, runtime, assets, LICENSE, manual) sem instalar drivers.

### Adaptar

- WiX Toolset v4/v5 ou o empacotador que o ambiente tiver instalado — só se `wix` / `candle` existir no PATH.
- Assinatura Authenticode fica fora do MSI de desenvolvimento privado.

### Rejeitar

- MSI que escolhe dispositivo de áudio, instala ASIO, ou regista VST3 em silêncio.
- Afirmar «instalador pronto» sem teste numa máquina limpa.

## Encaminhamento

QA: script `Build-CueDeckMsi.ps1` falha de forma honesta se o WiX não estiver instalado; não gera MSI vazio.

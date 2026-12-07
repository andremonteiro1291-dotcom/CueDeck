# BUILD — Compilação e distribuição

## Responsabilidade

CMake, dependências e builds Windows; CI, pacotes portáteis e instalador; recursos de marca e versões; licenças e reprodução do build.

## Ficheiros que controla

`packaging/**`, `scripts/Build-CueDeckMsi.ps1`, `scripts/Package-CueDeckPortable.ps1`, `scripts/Check-WindowsToolchain.ps1`, `scripts/Write-ReproSourceManifest.ps1`, `scripts/Write-PortableMediaReport.ps1`.

Não controla `CMakeLists.txt` — pertence ao COORD.

## Estado atual confirmado

Verificado nesta sessão:

- Preset `windows-msvc-release` configurado; JUCE fixado em 9.0.5 (commit `d60b7a78030661574a615b586d9325ba7a7fa7dd`).
- Executável gerado: `build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe` (~7,8 MB).
- `JUCE_ASIO=0` e `JUCE_WEB_BROWSER=0`, `JUCE_USE_CURL=0` nas definições de compilação. **ASIO não está compilado.**
- `packaging/CueDeck.wxs` existe; sem WiX no PATH o script de MSI sai com código 2. Não há MSI.
- Pacote portátil: `Package-CueDeckPortable.ps1` gera `dist/CueDeck-portable` com relatório de media.
- `dist/` e `docs/reports/` estão no `.gitignore`.
- `Write-ReproSourceManifest.ps1` produz manifesto; não produz tarball completo.

## Decisões importantes

- Nunca inventar um MSI nem declarar build de instalador sem WiX.
- Não incluir segredos, ficheiros gerados ou media do operador nos pacotes versionados.
- ASIO exige decisão explícita (SDK e licença) antes de ser ativado no CMake.

## Última alteração

Nenhuma nesta sessão.

## Testes executados

- `cmake --build ... --target CueDeck` → compila, 0 erros, 0 avisos (2026-11-13).
- CTest: ver `QA.md`. O número reportado não é fiável enquanto `cuedeck_output_routing_test` não recompilar.
- Não foi gerado pacote portátil nem MSI nesta sessão.

## Problemas pendentes

- MSI bloqueado por ausência de WiX Toolset.
- Sem assinatura Authenticode.
- ASIO desativado no CMake; qualquer menção a ASIO deve dizer que não está compilado.
- Sem CI configurado no repositório.

## Próximo passo

Aguarda. A decisão sobre instalar WiX e sobre ativar ASIO pertence ao utilizador, não ao agente.

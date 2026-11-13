<div align="center">

<img src="docs/CueDeck_Logo_Pads/PNG/CueDeck_Logo_800.png" alt="CueDeck" width="420" />

# O som certo. No momento certo.

**Operação de áudio para teatro, eventos e música ao vivo — no Windows.**

Prepare o espetáculo, organize as cues e controle a reprodução num único espaço de trabalho.

![Plataforma: Windows x64](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D4?style=flat-square)
![Estado: em desenvolvimento](https://img.shields.io/badge/estado-em%20desenvolvimento-D99A20?style=flat-square)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square)
![JUCE 9.0.5](https://img.shields.io/badge/JUCE-9.0.5-80C342?style=flat-square)
[![Licença: AGPLv3](https://img.shields.io/badge/licen%C3%A7a-AGPLv3-663399?style=flat-square)](LICENSE)

[Começar](#começar) · [Funcionalidades](#funcionalidades) · [Compilar](#compilar-a-partir-do-código) · [Manual](docs/manual-operador.md) · [Limitações](docs/limitacoes.md)

</div>

---

> **Versão de desenvolvimento · 0.1.0**
>
> O CueDeck ainda não é um produto final nem está certificado para operação de espetáculos. Funcionalidades disponíveis, protótipos e metas futuras estão separados abaixo. Valide sempre o seu computador, dispositivos e projeto antes de uma utilização ao vivo.

## O que é o CueDeck?

O CueDeck é uma aplicação desktop para preparar e operar sequências de áudio: entradas de cena, ambientes, efeitos, música e transições. Combina uma lista de cues, pads, biblioteca de áudio, mixer e configuração de saídas numa interface local baseada em JUCE.

Foi pensado para quem precisa de **saber o que está selecionado, o que vai tocar a seguir e o que já está em reprodução**, sem confundir edição com disparo.

- **Teatro e dança:** organização de cenas, ambientes e efeitos por sequência.
- **Eventos e apresentações:** reprodução de entradas, separadores e momentos musicais.
- **Música ao vivo e ensaio:** disparos por pads, controlo MIDI e saídas configuráveis, dentro das limitações atuais.

A operação é local; não exige um serviço cloud para reproduzir áudio.

## Funcionalidades

### Cues e operação

- Lista de cues com criação, renomeação, duplicação, reordenação, pesquisa, cores e notas.
- Separação entre **seleção**, **cue preparada para GO** e **instâncias em reprodução**.
- Reprodução direta da seleção ou disparo sequencial com GO.
- Pausa, retoma, repetição e paragem por cue, além dos controlos globais de transporte.
- Cues de espera, grupos paralelos/sequenciais e transições Manual, AutoContinue e AutoFollow.
- Pads para disparo e painel **Em reprodução** com acompanhamento das instâncias ativas.

### Biblioteca e edição

- Importação de vários ficheiros e por arrastar e largar.
- Criação de cues a partir da biblioteca ou atribuição de áudio a uma cue existente.
- Inspetor organizado em **Geral**, **Áudio**, **Saídas** e **Notas**.
- Regiões de áudio e estrutura de edição não destrutiva.
- Timeline com divisão no playhead; as restantes ferramentas de edição ainda não estão completas.
- Painéis e divisórias ajustáveis, com layout guardado nesta máquina.

### Áudio e saídas

- Mixer com ganhos, mute e solo de buses.
- Saídas com nomes, dispositivo e canais configuráveis.
- Vários envios por cue, com níveis independentes, a partir de uma única voz.
- Saída secundária estéreo com ASRC parcial; utilização com duas interfaces ainda por certificar.
- Gravação de masters; preview e click não entram nessa gravação.
- Pool de vozes de omissão: **16**. Metas superiores dependem de medições, não de promessas.

### Controlo e proteção da sessão

- Atalhos de teclado, seleção de portas MIDI e MIDI Learn.
- Envio MIDI por cue e suporte limitado de MSC Sound/MMC.
- Snapshots de ganhos de bus — sem estado de plugins.
- Modos de preparação, ensaio e espetáculo, com restrições de edição durante a operação ao vivo.
- Preflight para identificar bloqueios e avisos antes de operar.
- Gravação atómica do projeto, backups rotativos e recuperação sem reprodução automática.
- Exportação de folha de cues, mapa MIDI e diagnóstico local.

## Começar

### Obter a aplicação

O caminho documentado nesta fase é **compilar o código e gerar o pacote portátil**. Consulte as [releases do repositório](https://github.com/andremonteiro1291-dotcom/CueDeck/releases) para verificar se existe um binário publicado; a presença deste link não garante uma release disponível.

### Primeiro ensaio

1. Abra `CueDeck.exe`. A demonstração carrega sem iniciar a reprodução automaticamente.
2. Em **Configurações → Áudio**, escolha o dispositivo e confirme sample rate e buffer.
3. Execute o **Preflight** com `Ctrl+P` e resolva os bloqueios apresentados.
4. Importe os ficheiros na **Biblioteca** e crie ou configure as cues.
5. Em **Saídas**, confirme dispositivos e canais; no inspetor, ajuste os envios de cada cue.
6. Selecione uma cue e use **Preparar GO** ou `Enter` na lista. Prima `Espaço` para disparar a cue preparada.
7. Guarde o projeto e ensaie a sequência completa antes de entrar em **Espetáculo**.

**Selecionar não é disparar.** Clicar numa linha serve para a selecionar. **Reproduzir** dispara a seleção; **GO** dispara a cue preparada.

### Atalhos essenciais

- `Espaço` — GO.
- `Enter` na lista — preparar a cue para GO.
- `Ctrl+Espaço` — pausa global.
- `Ctrl+.` — Stop global.
- `Esc` — PANIC; com PANIC ativo, `R` rearma sem disparar.
- `Ctrl+S` — guardar o projeto.
- `Ctrl+O` — abrir um projeto.
- `Ctrl+F` na lista — pesquisar cues.
- `F2` — renomear a seleção.
- `Ctrl+P` — abrir o Preflight.
- `Ctrl+1` a `Ctrl+6` — alternar entre as seis vistas principais.

O contexto de foco e o modo de operação podem limitar atalhos. Consulte o [manual do operador](docs/manual-operador.md) para os restantes comandos.

## Compilar a partir do código

### Requisitos

- **Windows 10/11 x64**.
- **Git**, para obter o projeto e a dependência JUCE.
- **CMake 3.28 ou superior**, respeitando também os requisitos do gerador Visual Studio instalado.
- **Visual Studio / Build Tools** com ferramentas de C++ e Windows SDK.
- **C++20** e **JUCE 9.0.5**, obtido pelo CMake através de FetchContent.
- Acesso à Internet na configuração inicial para obter dependências.

**Atenção ao gerador:** os presets atuais usam `Visual Studio 18 2026`. Para outra versão do Visual Studio, adapte o gerador em `CMakePresets.json` antes de configurar. O ambiente registado no projeto usa CMake 4.3.2 e VS Build Tools 2026.

### Release

Num Developer PowerShell com o ambiente MSVC disponível, execute a partir da pasta do projeto:

```powershell
git clone https://github.com/andremonteiro1291-dotcom/CueDeck.git
cd CueDeck
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
```

Executável gerado:

`build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe`

### Debug

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug --config Debug
ctest --preset windows-msvc-debug --output-on-failure
```

### Smoke test

```powershell
.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe --smoke
```

### Pacote portátil

Depois de compilar Release:

```powershell
.\scripts\Package-CueDeckPortable.ps1
```

O pacote fica em `dist/CueDeck-portable`, incluindo executável, recursos de demonstração, licença e documentação de operação. O script **recria a pasta de destino**; não guarde aí projetos ou ficheiros que pretenda preservar.

O pacote não instala drivers de áudio. A criação de MSI tem um [script próprio](scripts/Build-CueDeckMsi.ps1), depende de WiX e não equivale a um instalador certificado ou assinado.

## Estado e validação

O [registo de progresso](PROGRESS.md) documenta **39/39 CTests aprovados em Release MSVC x64 na revisão de 12/11/2026**. Este número descreve essa execução registada, não um estado de CI em tempo real nem uma certificação das alterações posteriores.

A suite inclui verificações de scheduler, persistência de projetos, routing de áudio em memória, interação com cues, pads, segurança de caminhos, protocolos MIDI e arranque da aplicação.

**Testes de software não substituem** ensaios com interfaces de áudio reais, controladores físicos, carga prolongada ou validação interativa da janela completa.

### Limitações importantes

- **ASIO desativado no build atual** (`JUCE_ASIO=0`); não existe certificação de hardware ASIO. WASAPI está ativado.
- **LTC/MTC desativados e desenvolvimento suspenso** por decisão do projeto. Cues Timecode estão bloqueadas; fixtures de teste não representam sincronização de hardware disponível.
- **OSC não implementado:** não existe servidor ativo nem envio de rede pelas cues OscSend.
- **Stream Deck / Companion:** investigação, sem integração de produto.
- **VST3 sem isolamento fora de processo:** um crash de plugin pode afetar a aplicação; não assumir uma cadeia de plugins de produção completa.
- **Grupos Stems:** sem cursor único de reprodução; esse modo não reproduz no GO.
- **Timeline parcial:** cortar, silêncio, normalização, exportação e pré-escuta ainda não estão disponíveis como ferramentas completas.
- **Desempenho por validar:** 128 vozes, 32 masters e ensaios de quatro horas continuam a ser metas, não garantias.
- **MSI e distribuição:** dependência de WiX, sem assinatura Authenticode nesta fase.

A lista detalhada está em [Limitações honestas](docs/limitacoes.md). Quando documentação histórica divergir, considere as atualizações datadas mais recentes e o comportamento do código.

## Estrutura do projeto

- `src/app` — arranque, sessão e coordenação de serviços.
- `src/audio` — motor, renderização, gravação e ASRC.
- `src/cues` — scheduler, cues e pads.
- `src/devices` — gestão de endpoints de áudio.
- `src/control` — comandos e controlo MIDI.
- `src/media` — importação, biblioteca, regiões e religações de media.
- `src/persistence` — projetos, serialização e projetos recentes.
- `src/plugins` — componentes de hosting de plugins.
- `src/ui` — interface JUCE e vistas de operação.
- `src/diagnostics` — exportação de diagnóstico.
- `tests` — testes unitários, áudio e interface.
- `scripts` — build auxiliar, empacotamento e medição.
- `docs` — arquitetura, contratos, manual e investigação.

A separação entre interface, domínio e motor mantém as regras de operação fora dos componentes visuais. Consulte a [arquitetura](docs/architecture.md) e os [contratos](docs/contracts/) para os limites entre módulos.

## Documentação

- [Manual do operador](docs/manual-operador.md) — preparação, transporte, projetos e controlos.
- [Limitações honestas](docs/limitacoes.md) — funções incompletas e validação pendente.
- [Progresso](PROGRESS.md) — checkpoints e resultados registados.
- [Arquitetura](docs/architecture.md) — módulos, fluxo de dados e threads.
- [Rastreabilidade de requisitos](REQUIREMENTS_TRACEABILITY.md) — ligação entre requisitos e implementação.
- [Especificação de referência](Prompt_Cursor_Audio_Show_Windows.md) — âmbito e objetivos do produto.
- [Decisões de arquitetura](docs/adr/) — decisões técnicas documentadas.
- [Licenças de terceiros](docs/licenses.md) — dependências e condições de distribuição.
- [Mockups de referência](docs/mockups/) — propostas visuais; **não são capturas que comprovem funcionalidades implementadas**.

## Contribuir e comunicar problemas

Encontrou um problema? Abra uma [issue](https://github.com/andremonteiro1291-dotcom/CueDeck/issues) com:

- Passos para reproduzir, resultado esperado e resultado observado.
- Versão ou commit utilizado e versão do Windows.
- Interface de áudio, driver, sample rate e buffer, quando relevantes.
- Diagnóstico exportado pela aplicação, revisto para remover informação pessoal ou caminhos sensíveis.

Para contribuir com código, consulte primeiro as limitações e a arquitetura. Prefira alterações pequenas, inclua testes adequados e descreva o que foi validado num [pull request](https://github.com/andremonteiro1291-dotcom/CueDeck/pulls). Não inclua credenciais, builds locais ou media sem autorização de distribuição.

## Licença

O CueDeck é software livre sob a **GNU Affero General Public License v3.0 (AGPLv3)**. Consulte o texto integral em [LICENSE](LICENSE).

JUCE e outras dependências têm condições próprias. Consulte [Licenças de terceiros](docs/licenses.md) antes de redistribuir binários ou modificar a configuração de dependências.

---

<div align="center">

**Prepare com clareza. Ensaie com rigor. Opere com controlo.**

[Explorar o código](https://github.com/andremonteiro1291-dotcom/CueDeck) · [Comunicar um problema](https://github.com/andremonteiro1291-dotcom/CueDeck/issues) · [Ler o manual](docs/manual-operador.md)

</div>

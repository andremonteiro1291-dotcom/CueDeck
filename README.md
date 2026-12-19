<div align="center">

<img src="docs/CueDeck_Logo_Pads/PNG/CueDeck_Logo_800.png" alt="CueDeck" width="420" />

# O som certo. No momento certo.

**Operação de áudio para teatro, eventos e música ao vivo — no Windows.**

Prepare o espetáculo, organize as cues e controle a reprodução num único espaço de trabalho.

![Plataforma: Windows x64](https://img.shields.io/badge/Windows-10%20%2F%2011%20x64-0078D4?style=flat-square)
![Versão: 0.9.4](https://img.shields.io/badge/vers%C3%A3o-0.9.4-2EA44F?style=flat-square)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square)
![JUCE 9.0.5](https://img.shields.io/badge/JUCE-9.0.5-80C342?style=flat-square)
[![Licença: AGPLv3](https://img.shields.io/badge/licen%C3%A7a-AGPLv3-663399?style=flat-square)](LICENSE)
[![Release](https://img.shields.io/github/v/release/andremonteiro1291-dotcom/CueDeck?style=flat-square)](https://github.com/andremonteiro1291-dotcom/CueDeck/releases/latest)

[Instalação](#instalação) · [Compatibilidade de projectos](#compatibilidade-de-projectos-cuedeck) · [Funcionalidades](#funcionalidades) · [Compilar](#compilar-a-partir-do-código) · [Estrutura](#estrutura-do-projeto) · [Licenças](#licença) · [Manual](docs/manual/index.html)

</div>

---

> **CueDeck v0.9.4** (desenvolvimento ativo)
>
> Ainda não é um produto final nem está certificado para operação de espetáculos. Valide sempre o computador, os dispositivos e o projeto antes de uma utilização ao vivo. Detalhe das limitações: [docs/limitacoes.md](docs/limitacoes.md).

### Novidades da 0.9.4

- Remoto web novo (Operação / Cues / Mixer / Pads), HTTP ligado por omissão, partilha do QR.
- Página de produção `/production` (cronómetro, mensagens, aviso de fim de cue).
- Pads 3×3 com volume, biblioteca na vista Pads e pré-definições de cues novas.
- Entrada TIME, IN/OUT como limite de reprodução, toast de definições guardadas.

## O que é o CueDeck?

O CueDeck é uma aplicação desktop para preparar e operar sequências de áudio: entradas de cena, ambientes, efeitos, música e transições. Combina lista de cues, pads, biblioteca, mixer, plugins e configuração de saídas numa interface local baseada em JUCE.

- **Teatro e dança:** cenas, ambientes e efeitos por sequência.
- **Eventos e apresentações:** entradas, separadores e momentos musicais.
- **Música ao vivo e ensaio:** pads, MIDI e saídas configuráveis, dentro das limitações atuais.

A operação é local; não exige cloud para reproduzir áudio.

## Funcionalidades

### Cues e operação

- Lista de cues com criação, renomeação, duplicação, reordenação, pesquisa, cores e notas.
- Separação entre **seleção**, **cue preparada para GO** e **instâncias em reprodução**. Standby mostra «Preparada · GO» (sem estados de prefetch na UI).
- **Definições → Atalhos**: perfil de teclado por máquina (captura, colisões, import/export JSON).
- GO, pausa, stop, PANIC; pads; painel **Em reprodução**.
- Modos de **entrada** da cue (não saída): **GO** (manual), **Follow** (entra quando a *anterior* acaba), **Continue** (entra no mesmo instante do GO da *anterior*), **TIME** (como Continue com atraso `entryDelaySec`; 0 s = Continue; GO manual ignora o atraso). Chaves: Manual / AutoFollow / AutoContinue / Time.
- **Parar anterior no GO** (crossfade coordenado nas cues da lista; pads/PREVIEW ficam).
- **Cue activa / desactiva** (saltada na standby e no GO); debounce do GO a 250 ms.
- **Editor de áudio** por cue (operações Remover/Silenciar/Manter/Ganho, Undo, Aplicar, Exportar WAV PCM 24-bit).
- **IN/OUT da região** limitam a reprodução e gravam no inspetor/janela (tempos com décimos; `endSec > 0` = fim explícito; `0` = até ao EOF; contrato em `PlayRegionLimits`).
- **Pads** em grelha **3×3** (9/página); modos Reiniciar / Sobrepor / Tocar-parar / Enquanto premido; **loop** e **volume (dB)** por pad; meia-aba de configuração; painel **Biblioteca** na própria vista (arrastar / menu / importar; persistidos no projecto). Abas de página com arrastar horizontal (scroll + mudar de página). Em ecrã estreito a biblioteca e os painéis laterais empilham sem sobrepor a grelha; divisor redimensionável; pads encolhem com a janela.
- **Prefetch** silencioso das próximas cues (aquece disco/decode; não aparece na lista nem bloqueia o GO).
- **Marcas de ensaio** + «Ensaiar a partir daqui»; **Corrigir último GO**.
- **Contadores** em reprodução (decorrido/restante); cronómetro de show (1.º GO aceite em Ensaio ou Espetáculo — UI, MIDI ou remoto; também na página `/production`); hint CPU/áudio.
- **Analisar áudio** (EBU R128 via **libebur128**: LUFS integrado, short-term, true peak); Trim implícito na reprodução; stub reserva 2.º PC; API remota com vozes e cronómetro.
- **Lista de cues** com colunas redimensionáveis (persistidas por máquina); **Ctrl+Z/Y** só para estrutura do projecto.
- **Remoto (HTTP local):** Definições → Remoto (ON/OFF, IP, URL com token, QR). UI web responsiva (Operação / Cues / Mixer) embutida no EXE (`src/remote/web`), sem CDN. API `api/state` + `api/cues` + `api/command` (go, pause, resume, stop, panic, select_cue, prepare_cue, set_gain) com dedupe por `commandId`. Rede técnica isolada; sem internet em espetáculo.
- **Tom de teste** (Definições → Áudio) em Ensaio; editor de áudio com onda (envelope min/max por pixel), janela expandida com zoom/seek; tempos de show/edição em **M:SS** / **H:MM:SS** em toda a UI; barra de carga da onda com progresso real do decode.
- **Definições** com abas horizontais (**Geral · Áudio · Remoto · Atalhos · MIDI · Sync**); Autosave na Geral; **cores por aba** (paleta na Geral); **pré-definições de cues novas** na Geral (entrada, fade in/out, ganho, loop — gravação imediata); Sync informativo (timecode numa versão futura).
- **Lista de cues:** cor da cue na linha completa; cues inactivas a cinzento com estado «Inactiva».
- **Tom de teste** (Ensaio): seno (freq. livre 20 Hz–20 kHz, log), rosa, white; **Soundcheck QDeck** — voz sempre em inglês («soundcheck QDeck left/right») + 2 s rosa L→R em ciclo; Iniciar/Parar manuais.
- **Biblioteca**: barra (Importar / Pasta / Renomear / Duplicar / Apagar / Revelar / ⋯) + menu de contexto; propriedades na faixa; importar pasta; substituir ficheiro; copiar caminho; selecção múltipla em apagar/duplicar; i18n. Painel lateral nas vistas **Cues** e **Pads** (Painéis → Biblioteca); redimensionável; em janelas estreitas empilha por cima do conteúdo.
- **Mixer:** LUFS/True Peak live por master; limitador (teto pós-fader + ZL opcional).
- **Now Playing** (3 linhas) com avisos 30/10/5; reserva 2.º PC LAN (MVP).
- **Diagnóstico de fecho:** logs de ciclo de vida em `%LocalAppData%\CueDeck\logs\` (`debug_console.log` + `lifecycle.log`) — arranque, motivo do quit, estado do áudio e stack trace.
- **Estabilidade áudio:** `prepareToPlay` das cadeias VST sob o mesmo lock que `setBuses` (evita UAF); callback sem realloc de scratch; logs de start/stop do dispositivo adiados à message thread (mitigação heap `0xC0000374`).

### Biblioteca, mixer e saídas

- Importação de media, inspetor (Geral / Áudio / Saídas / Notas), mixer com mute/solo.
- Vários envios por cue; saídas com dispositivo e canais configuráveis.
- Preflight (`Ctrl+P`), snapshots de ganhos de bus, gravação atómica de projeto.

### Plugins e FX (v0.9.4)

| Tipo | Plugins |
|------|---------|
| **Built-in** | **Frequalizer EQ** (compilado, BSD-3) · **ZL Equalizer 2** · **ZL Compressor** · **ZL Limiter** (VST3 oficiais AGPLv3 em `plugins/` junto do EXE) |
| **Externos** | Qualquer VST3 no host (ex. TDR Nova); editores IPlugView corrigidos |

- Removidos do catálogo os compressores/gates CueDeck com UI caseira.
- Painel **Debug** (Ajuda / `F12`) para rastrear carga de plugins e editores.
- Os ZL vêm **no repositório e no pacote** (`third_party/zl_bundled` → `plugins/`); não dependem de pastas VST3 do utilizador.

## Compatibilidade de projectos (`.cuedeck`)

Os ficheiros de projecto são **JSON** (extensão `.cuedeck` ou `.json`) com um campo inteiro `schemaVersion`. A versão da app (ex. 0.9.0 / 0.9.1) e o schema do ficheiro são conceitos distintos: várias releases da app podem partilhar o mesmo schema.

| Schema | Introduzido aproximadamente | Notas |
|--------|------------------------------|--------|
| **1** | CueDeck ≤ 0.9.0 | Formato base; `deviceSlots` podem estar em falta |
| **2** | CueDeck 0.9.1 | Slots de dispositivo normalizados; routing migrado de endpoints legados |

**Política (sempre):**

1. **Para a frente:** um projecto com schema *antigo* (desde o mínimo suportado) **abre** numa app mais recente. A app migra em memória para o schema actual e marca o projecto como modificado; a próxima gravação escreve o schema novo.
2. **Para trás / futuro:** um projecto com schema *superior* ao que a app conhece **não abre**. Surge um diálogo a pedir actualização do CueDeck — não há “downgrade” silencioso nem corrupção do ficheiro.
3. Ficheiros sem `schemaVersion` são tratados como schema **1**.
4. Constantes no código: `kProjectSchemaCurrent` / `kProjectSchemaMinSupported` em `src/persistence/ProjectStore.h`.

**Na prática (0.9.0 ↔ 0.9.1):** ambos usam schema compatível (1→2). Um `.cuedeck` da 0.9.0 abre na 0.9.1 com migração. Um ficheiro já gravado como schema 2 na 0.9.1 **não** abre numa build antiga que só conheça schema 1.

Ao adicionar campos incompatíveis no futuro, **incremente** `kProjectSchemaCurrent` e acrescente um passo em `ProjectStore::migrateSchemaStep`.

## Instalação

### MSI (recomendado — atualizações in-app)

1. Descarregue o **MSI** em [Releases](https://github.com/andremonteiro1291-dotcom/CueDeck/releases/latest) (`CueDeck-*-x64.msi`).
2. Execute o instalador (pode pedir UAC). Destino: `%ProgramFiles%\CueDeck\`.
3. Abra o CueDeck pelo menu Iniciar.

**Ajuda → Verificar atualizações** descarrega o MSI da release mais recente, mostra um diálogo modal com a **versão de destino destacada**, as **notas da release** (corpo GitHub), barra de progresso, e corre o instalador por cima da versão actual (com UAC). O checkbox «Reiniciar a app» (pré-seleccionado) reabre o CueDeck após o MSI.

**Convenção de release (permanente — ver `AGENTS.md`):** cada build enviada ao GitHub actualiza `README.md` e os ficheiros de licenças (`docs/licenses.md`, `third_party/THIRD_PARTY_UI_LICENSES.md`) com dependências e versões actuais; a janela de updates mostra versão de destino + release notes da tag.

Com WiX no PATH, a partir do código:

```powershell
.\scripts\Package-CueDeckPortable.ps1
.\scripts\Build-CueDeckMsi.ps1
```

O MSI 0.9.4 inclui WixUI_Minimal (bem-vindo / progresso / conclusão), atalhos no menu Iniciar e Ambiente de Trabalho com ícone CueDeck, e arranque opcional da app no fim da instalação. Sem assinatura Authenticode nesta fase. Não instala drivers de áudio nem regista VST3 no sistema.

### Pacote portátil (alternativa)

1. Descarregue o zip (`CueDeck-*-windows-x64-portable.zip`) na mesma página de Releases.
2. Extraia para uma pasta à sua escolha (ex. `D:\CueDeck\`) e execute `CueDeck.exe`.
3. A pasta `plugins\` (ZL) deve ficar **ao lado** do executável.

A atualização automática in-app **não** usa o zip — apenas o MSI.

### Primeiro ensaio

1. Abra `CueDeck.exe` (a demo não inicia áudio sozinha).
2. **Configurações → Áudio:** dispositivo, sample rate e buffer.
3. **Preflight** (`Ctrl+P`) e resolva bloqueios.
4. Importe media na **Biblioteca**; confirme **Saídas** e envios no inspetor.
5. Prepare GO (`Enter` na lista) e dispare com `Espaço`. Ensaie antes do modo **Espetáculo**.

**Selecionar não é disparar.** **Reproduzir** usa a seleção; **GO** usa a cue preparada.

### Atalhos essenciais

| Tecla | Ação |
|-------|------|
| `Espaço` | GO |
| `Enter` (lista) | Preparar GO |
| `Ctrl+Espaço` | Pausa global |
| `Ctrl+.` | Stop global |
| `Esc` | PANIC (`R` rearma) |
| `Ctrl+S` / `Ctrl+O` | Guardar / Abrir |
| `Ctrl+Z` / `Ctrl+Y` | Desfazer / Refazer (estrutura do projecto; não transporte) |
| `Ctrl+P` | Preflight |
| `F12` | Painel Debug |
| `Ctrl+1`…`6` | Vistas principais |

Manual completo: [docs/manual/index.html](docs/manual/index.html) (também na pasta `manual\` do pacote).

## Compilar a partir do código

### Requisitos

- Windows 10/11 **x64**
- Git, **CMake ≥ 3.28**, Visual Studio / Build Tools com C++ e Windows SDK
- **C++20**; **JUCE 9.0.5** via FetchContent (Internet na primeira configuração)
- Preset atual: gerador `Visual Studio 18 2026` em `CMakePresets.json` (adapte se a sua VS for outra)

### Release

```powershell
git clone https://github.com/andremonteiro1291-dotcom/CueDeck.git
cd CueDeck
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release --config Release
ctest --preset windows-msvc-release --output-on-failure
```

EXE: `build/windows-msvc-release/CueDeck_artefacts/Release/CueDeck.exe`  
O POST_BUILD copia os VST3 ZL para `…/Release/plugins/`.

### Debug

```powershell
cmake --preset windows-msvc-debug
cmake --build --preset windows-msvc-debug --config Debug
```

### Pacote a partir do build

```powershell
.\scripts\Package-CueDeckPortable.ps1
```

Saída: `dist/CueDeck-portable` (recria a pasta de destino).

Smoke: `.\build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe --smoke`

## Estrutura do projeto

```
CueDeck/
├── src/                 # Aplicação (app, audio, cues, plugins, ui, remote, …)
│   ├── remote/web/      # HTML/CSS/JS do controlo remoto e da página de produção (BinaryData)
│   └── failover/        # Base P0 do failover (ainda não ligada ao EXE)
├── tests/               # CTest (unitário / áudio / UI) + harness web remoto
├── locales/             # Traduções da UI (JSON)
├── scripts/             # Portátil, MSI, toolchain, relatórios
├── packaging/           # CueDeck.wxs (MSI), manifesto Windows
├── cmake/               # Versionamento Git
├── docs/                # Manual, licenças, progresso, planos, investigação
│   ├── plans/           # Planos de produto / prompts de desenvolvimento
│   ├── PROGRESS.md
│   └── REQUIREMENTS_TRACEABILITY.md
├── assets/
│   ├── demo/            # Media de demonstração (testes)
│   └── test_tones/      # WAV do soundcheck
├── third_party/         # Dependências vendorizadas (ver README lá)
│   ├── zl_bundled/      # VST3 oficiais ZL (EQ / Comp / Limiter)
│   ├── Frequalizer/     # EQ built-in (fonte + assets)
│   ├── ff_meters/       # Medidores (módulo JUCE)
│   └── qrcodegen/       # QR do remoto HTTP
├── CMakeLists.txt
├── CMakePresets.json
├── AGENTS.md
└── LICENSE              # AGPLv3 do CueDeck
```

- `build/` e `dist/` são gerados localmente (não versionados). A app e o CMake continuam a usar `assets/demo`, `assets/test_tones`, `locales/` e `build/<preset>/` nos caminhos originais.
- Host VST3: `CUEDECK_WITH_VST3=ON` nos presets (SDK embutido no JUCE).

Detalhe de módulos: [docs/architecture.md](docs/architecture.md). Layout de instalação: [docs/instalacao-estrutura.md](docs/instalacao-estrutura.md).

## Limitações (resumo)

- ASIO desativado (`JUCE_ASIO=0`); WASAPI ativo.
- LTC/MTC e OSC não disponíveis como produto; Stream Deck/Companion só investigação.
- VST3 **sem** isolamento fora de processo.
- Desempenho alvo (muitas vozes / ensaios longos) ainda por certificar.

Lista completa: [docs/limitacoes.md](docs/limitacoes.md).

## Documentação

- [Manual HTML](docs/manual/index.html) · [Manual rápido](docs/manual-operador.md)
- [Licenças de terceiros](docs/licenses.md) · [UI / FX de terceiros](third_party/THIRD_PARTY_UI_LICENSES.md)
- [Progresso](docs/PROGRESS.md) · [Rastreabilidade](docs/REQUIREMENTS_TRACEABILITY.md) · [ADRs](docs/adr/) · [Planos](docs/plans/)

## Contribuir

Abra uma [issue](https://github.com/andremonteiro1291-dotcom/CueDeck/issues) com passos, versão/commit, Windows e dispositivo de áudio. PRs pequenos, com testes e sem credenciais, builds locais ou media sem autorização.

## Licença

O CueDeck é **GNU Affero GPL v3.0** — ver [LICENSE](LICENSE).

Dependências (JUCE, ZL Audio, Frequalizer, ff_meters, qrcodegen, etc.): [docs/licenses.md](docs/licenses.md).  
Os VST3 ZL redistribuídos são AGPLv3 (binários oficiais não modificados); a fonte correspondente está nos repositórios [ZL-Audio](https://github.com/ZL-Audio).

---

<div align="center">

**Prepare com clareza. Ensaie com rigor. Opere com controlo.**

[Código](https://github.com/andremonteiro1291-dotcom/CueDeck) · [Release v0.9.4](https://github.com/andremonteiro1291-dotcom/CueDeck/releases/tag/v0.9.4) · [Issues](https://github.com/andremonteiro1291-dotcom/CueDeck/issues)

</div>

# Estrutura de instalação e dados — CueDeck (Windows 10/11)

Documento de arquitectura de pastas. Objectivo: instalação previsível, dados do
utilizador separados do binário, limpeza de temporários e crash dumps fáceis de
recolher. MSI e pacote portátil seguem a **mesma** árvore de dados de utilizador.

## 1. Instalação (binário)

| Modo | Localização | Conteúdo |
|---|---|---|
| **MSI** (`InstallScope=perMachine`, recomendado) | `%ProgramFiles%\CueDeck\` | `CueDeck.exe`, `LICENSE`, docs embutidos, `assets\demo\`, `plugins\` |
| **Portátil** (zip, secundário) | Pasta escolhida pelo operador (ex. `D:\CueDeck-portable\`) | Mesmos ficheiros; tudo relativo ao `.exe` |

- Não escrever projectos, preferências nem dumps dentro de `Program Files`.
- Atalho Start Menu → WorkingDirectory = pasta de instalação.
- Registo (MSI): `HKLM\Software\CueDeck\InstallDir` = pasta instalada (já no `CueDeck.wxs`).
- **Atualização in-app** descarrega o MSI da GitHub Release e corre `msiexec /i … /passive /norestart` (UAC). `MajorUpgrade` substitui a versão anterior em Program Files; **não** apaga `%APPDATA%\CueDeck` nem LocalAppData.

## 2. Dados do utilizador (Roaming)

Raiz: **`%APPDATA%\CueDeck\`** (`File::userApplicationDataDirectory` / JUCE).

| Subpasta / ficheiro | Uso |
|---|---|
| `recent-projects.json` | Lista de projectos recentes |
| `*.settings` / layout JUCE | Layout da UI (`CueDeck-layout`) |
| `*.plugins.xml` | Cache KnownPluginList VST3 |

Preferências que podem acompanhar o perfil Windows (roaming). Não colocar dumps nem media pesada aqui.

## 3. Dados locais da máquina (Local)

Raiz: **`%LOCALAPPDATA%\CueDeck\`** (`File::windowsLocalAppData`).

| Subpasta / ficheiro | Uso |
|---|---|
| `crashes\` | Mini-dumps `.dmp` (CrashDump) |
| `logs\` | Logs de sessão (futuro / diagnóstico contínuo) |
| `temp\` | Scratch de projecto, pacotes de update, ficheiros temporários **da app** |
| `cache\` | Caches regeneráveis (ASRC, media probes, etc.) |
| `session.lock` | Detecção de fecho anormal (local à máquina) |
| `window-state.json` | Estado da janela / painéis por máquina |
| `history\<chave>\` | Até 10 versões FIFO do projecto |

## 4. Documentos do operador

Raiz: **`%USERPROFILE%\Documents\CueDeck\`**.

| Conteúdo | Notas |
|---|---|
| Diagnóstico `.md` | Export Configurações → Geral |
| Folha de cues TSV | Export |
| Mapa MIDI | Export |
| Projectos (sugestão) | Guardar como… / pacotes `.cuedeck` |

Projectos `.cuedeck` (legado `.json`) podem viver em qualquer pasta. O estado da janela
grava-se **no ficheiro do projecto** (`windowState`) e **por máquina** em
`%LOCALAPPDATA%\CueDeck\window-state.json`. Ao abrir: prioridade ao projecto; senão máquina.

Presets VST3 (`stateXml`) ficam **dentro** do `.cuedeck`. Pacote com biblioteca:
pasta + `media/` (nome fixo); ZIP opcional.

## 5. Temporários

| Tipo | Onde | Limpeza |
|---|---|---|
| Scratch de projecto (Novo / demo em memória) | `%LOCALAPPDATA%\CueDeck\temp\` | Remover ficheiros `scratch-*` com mais de 7 dias no arranque |
| Temporários de sistema (FileChooser, OS) | `%TEMP%` | Responsabilidade do Windows |
| Updates descarregados | `%LOCALAPPDATA%\CueDeck\temp\` (UpdateService) | Apagar após instalar / falha |

## 6. Logs e crash dumps

| Artefacto | Caminho |
|---|---|
| Crash dump | `%LOCALAPPDATA%\CueDeck\crashes\CueDeck-YYYYMMDD-HHMMSS.dmp` |
| PDB da build | Arquivado na Release GitHub (não instalado no cliente) |
| Diagnóstico manual | `Documents\CueDeck\diagnostico-*.md` |

## 7. Media e biblioteca

| Modo | Media demo / importada |
|---|---|
| Dev (CMake) | `CUEDECK_SOURCE_DIR/assets/demo` (+ `imported\`) |
| MSI / portátil | `<install>\assets\demo` e `<install>\assets\demo\imported` (escrita se a pasta for gravável; portátil sim, Program Files pode exigir UAC — importar para Documents se necessário) |

## 8. Pacote de projecto (biblioteca)

| Opção | Resultado |
|---|---|
| **Guardar projecto** | Só o ficheiro `.cuedeck` (caminhos absolutos ou relativos intactos) |
| **Guardar projecto com biblioteca** | Pasta `<nome>/` + `<nome>.cuedeck` + subpasta fixa **`media/`** com cópias; caminhos → `media/ficheiro.ext` |
| ZIP | Opcional no diálogo (por defeito só pasta) |

Ao abrir com media em falta: diálogo **ficheiro a ficheiro** (Localizar / Mais tarde); o caminho novo é **gravado** no projecto.

Presets VST3 (`stateXml`) vão **dentro** do `.cuedeck` (não numa pasta à parte).

## 9. Extensão e MSI

| Item | Valor |
|---|---|
| Extensão | `.cuedeck` (legado `.json` ainda abre) |
| Associação MSI | `HKLM\Software\Classes\.cuedeck` → `CueDeck.Project` → `CueDeck.exe "%1"` |
| Ícone | `CueDeck.ico` instalado junto do EXE |

## 10. Consistência MSI vs portátil

Ambos usam **AppPaths** no código:

- Binário → `AppPaths::installRoot()` (pai do `.exe`)
- Preferências / recentes / plugins → Roaming
- Crashes / temp / logs / histórico / window-state → Local
- Exports → Documents

Diferença apenas na origem do executável e dos assets embutidos.

## 11. Checklist de implementação

- [x] Documento desta estrutura
- [x] API `cuedeck::app::AppPaths`
- [x] CrashDump → `localRoot()/crashes`
- [x] Exports AppSession / Preflight → `documentsRoot()`
- [x] Scratch project / updates → `tempDirectory()`
- [x] Comentários / InstallDir / associação `.cuedeck` no `CueDeck.wxs`
- [x] Pacote com biblioteca (`ProjectPackage` + `media/`)
- [x] Resolvedor de media em falta (por ficheiro)
- [ ] Limpeza automática de `temp\` no arranque (próximo passo)
- [ ] Burn + VC++ redistributable (instalador)

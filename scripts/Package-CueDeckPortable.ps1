#Requires -Version 5.1
<#
.SYNOPSIS
  Empacota o CueDeck Release num folder portátil (sem instalador de drivers).

.DESCRIPTION
  Copia o executável Release, o runtime MSVC detectável junto do exe (se
  existir) e os assets de demonstração. Não instala ASIO, não altera o sample
  rate do sistema e não regista VST3.
#>
param(
  [string]$BuildDir = "$PSScriptRoot\..\build\windows-msvc-release\CueDeck_artefacts\Release",
  [string]$OutDir = "$PSScriptRoot\..\dist\CueDeck-portable"
)

$ErrorActionPreference = "Stop"

& "$PSScriptRoot\Test-CueDeckEncoding.ps1" -RepoRoot (Resolve-Path "$PSScriptRoot\..").Path
if ($LASTEXITCODE -ne 0) {
  throw "Test-CueDeckEncoding falhou — corrija mojibake antes do pacote."
}

$exe = Join-Path $BuildDir "CueDeck.exe"
if (-not (Test-Path $exe)) {
  throw "CueDeck.exe não encontrado em $BuildDir. Compile Release primeiro."
}

if (Test-Path $OutDir) {
  Remove-Item -Recurse -Force $OutDir
}
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $OutDir "assets\demo") | Out-Null

Copy-Item $exe (Join-Path $OutDir "CueDeck.exe")
Get-ChildItem $BuildDir -Filter "*.dll" -ErrorAction SilentlyContinue |
  ForEach-Object { Copy-Item $_.FullName $OutDir }

# VST3 ZL Audio embutidos (AGPLv3): junto do EXE, sem pastas externas no PC do utilizador.
$pluginsOut = Join-Path $OutDir "plugins"
$pluginsBuild = Join-Path $BuildDir "plugins"
$pluginsBundled = Join-Path $PSScriptRoot "..\third_party\zl_bundled"
$pluginsSrc = $null
if (Test-Path $pluginsBuild) {
  $pluginsSrc = $pluginsBuild
} elseif (Test-Path $pluginsBundled) {
  $pluginsSrc = (Resolve-Path $pluginsBundled).Path
}
if ($null -eq $pluginsSrc) {
  throw "Pasta plugins ZL em falta (esperado em $pluginsBuild ou $pluginsBundled)."
}
New-Item -ItemType Directory -Force -Path $pluginsOut | Out-Null
foreach ($bundle in @("ZL Equalizer 2.vst3", "ZL Compressor.vst3", "ZL Limiter.vst3")) {
  $src = Join-Path $pluginsSrc $bundle
  if (-not (Test-Path $src)) {
    throw "Bundle ZL em falta: $src"
  }
  $dest = Join-Path $pluginsOut $bundle
  Copy-Item $src $dest -Recurse -Force
  Get-ChildItem $dest -Recurse -Filter "desktop.ini" -Force -ErrorAction SilentlyContinue |
    Remove-Item -Force -ErrorAction SilentlyContinue
}

$icoSrc = Join-Path $PSScriptRoot "..\docs\CueDeck_Logo_Pads\ICO\CueDeck.ico"
if (Test-Path $icoSrc) {
  Copy-Item $icoSrc (Join-Path $OutDir "CueDeck.ico")
}

$demoSrc = Join-Path $PSScriptRoot "..\assets\demo"
Get-ChildItem $demoSrc -File -ErrorAction SilentlyContinue |
  Where-Object { $_.Name -notlike "imported*" } |
  ForEach-Object { Copy-Item $_.FullName (Join-Path $OutDir "assets\demo\$($_.Name)") }

$root = Join-Path $PSScriptRoot ".."
foreach ($lic in @("LICENSE", "docs\licenses.md", "docs\manual-operador.md", "docs\limitacoes.md")) {
  $src = Join-Path $root $lic
  if (Test-Path $src) {
    $destName = Split-Path $lic -Leaf
    Copy-Item $src (Join-Path $OutDir $destName)
  }
}

$manualSrc = Join-Path $root "docs\manual"
$manualDst = Join-Path $OutDir "manual"
if (Test-Path $manualSrc) {
  if (Test-Path $manualDst) { Remove-Item $manualDst -Recurse -Force }
  Copy-Item $manualSrc $manualDst -Recurse
}

$readme = Join-Path $OutDir "LEIA-ME.txt"
@"
CueDeck — pacote portátil (desenvolvimento)

- Licença: AGPLv3 (ver LICENSE). Notas de terceiros em licenses.md.
- Manual do utilizador (HTML): pasta manual\ (Ajuda → Manual / Sobre).
- Manual rápido (legado): manual-operador.md.
- Limitações honestas: limitacoes.md.
- Plugins built-in ZL (EQ/Compressor/Limiter): pasta plugins\ junto deste EXE (AGPLv3).
- Não instala drivers de áudio.
- Não escolhe um dispositivo por omissão em silêncio.
- Corra CueDeck.exe e use Configurações + Preflight (Ctrl+P) antes do ensaio.
- ASIO só existe se o driver da placa já estiver instalado no Windows.
- Ver media-report.md e source-manifest.md neste folder.
- OSC e Stream Deck/Companion ainda não estão implementados.
- Folha de cues / diagnóstico: Configurações → Geral (Documentos\CueDeck).
- Transporte: Space=GO · Ctrl+Space=Pausa · Ctrl+.=Stop · Esc=PANIC · R=Rearmar (com PANIC).
- Lista de cues: Ctrl+F filtrar (nº/nome/tipo/notas), Enter no Nº arma standby, Ctrl+J ir à standby.
- Vistas: Ctrl+1…6 (inclui Timeline). Folha: Ctrl+E. Diagnóstico: Ctrl+Shift+D. Restaurar .bak em Configurações → Geral.
- TC na barra: «TC interno · sem lock HW»; LOCK = frame LTC fixture (software), sem certificação LTC/MTC físico.
- CTests offline: 35 (Release MSVC x64) — não substituem ensaio de hardware.
- Este pacote não é certificação de hardware.
"@ | Set-Content -Path $readme -Encoding UTF8

& "$PSScriptRoot\Write-PortableMediaReport.ps1" -PortableDir $OutDir
& "$PSScriptRoot\Write-ReproSourceManifest.ps1" -OutFile (Join-Path $OutDir "source-manifest.md")

Write-Host "Pacote portátil em: $OutDir"

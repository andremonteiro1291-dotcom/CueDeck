#Requires -Version 5.1
<#
.SYNOPSIS
  Constrói o MSI do CueDeck a partir do pacote portátil, se o WiX existir.

.DESCRIPTION
  Exige o folder portátil (Package-CueDeckPortable.ps1). Se o WiX não estiver
  no PATH, sai com código 2 e mensagem clara — não inventa um MSI vazio.
  Com candle/light (WiX v3) ou wix (v4+), compila packaging/CueDeck.wxs.
  A versão do MSI vem de `project(CueDeck VERSION …)` no CMakeLists.txt.
  Não assina Authenticode. Não instala drivers.
#>
param(
  [string]$PortableDir = "$PSScriptRoot\..\dist\CueDeck-portable",
  [string]$OutDir = "$PSScriptRoot\..\dist",
  [string]$WxsPath = "$PSScriptRoot\..\packaging\CueDeck.wxs",
  [string]$CMakeLists = "$PSScriptRoot\..\CMakeLists.txt"
)

$ErrorActionPreference = "Stop"
$PortableDir = (Resolve-Path $PortableDir).Path
$WxsPath = (Resolve-Path $WxsPath).Path
$CMakeLists = (Resolve-Path $CMakeLists).Path

function Get-CueDeckVersion {
  param([string]$Path)
  $line = Select-String -Path $Path -Pattern 'project\s*\(\s*CueDeck\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)' |
          Select-Object -First 1
  if (-not $line) {
    throw "Não foi possível ler a versão em $Path (project(CueDeck VERSION x.y.z))."
  }
  return $line.Matches[0].Groups[1].Value
}

$ProductVersion = Get-CueDeckVersion -Path $CMakeLists
if ($ProductVersion -notmatch '^\d+\.\d+\.\d+$') {
  throw "Versão inválida (semver major.minor.patch esperado): $ProductVersion"
}

if (-not (Test-Path (Join-Path $PortableDir "CueDeck.exe"))) {
  throw "Pacote portátil em falta. Corra primeiro Package-CueDeckPortable.ps1."
}

foreach ($required in @("LICENSE", "LEIA-ME.txt")) {
  if (-not (Test-Path (Join-Path $PortableDir $required))) {
    throw "Ficheiro obrigatório em falta no portátil: $required"
  }
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$msiOut = Join-Path $OutDir "CueDeck-$ProductVersion-x64.msi"

$wix = Get-Command wix -ErrorAction SilentlyContinue
$candle = Get-Command candle -ErrorAction SilentlyContinue
$light = Get-Command light -ErrorAction SilentlyContinue

if (-not $wix -and -not $candle) {
  Write-Host "WiX não está instalado neste PATH."
  Write-Host "O CueDeck overnight entrega o folder portátil, não um MSI."
  Write-Host "Ver docs/research/praticas-msi-wix.md e packaging/CueDeck.wxs."
  exit 2
}

Write-Host "Versão do produto: $ProductVersion"

if ($wix) {
  Write-Host "WiX CLI detectado. A compilar $WxsPath ..."
  & $wix.Source build $WxsPath -d PortableDir="$PortableDir" -d ProductVersion="$ProductVersion" -o $msiOut
  if ($LASTEXITCODE -ne 0) {
    throw "wix build falhou com código $LASTEXITCODE"
  }
} else {
  if (-not $light) {
    Write-Host "candle encontrado sem light. Instale o WiX Toolset completo."
    exit 2
  }
  $obj = Join-Path $OutDir "CueDeck.wixobj"
  Write-Host "WiX v3 (candle/light) detectado. A compilar $WxsPath ..."
  & $candle.Source -nologo -dPortableDir="$PortableDir" -dProductVersion="$ProductVersion" -out $obj $WxsPath
  if ($LASTEXITCODE -ne 0) {
    throw "candle falhou com código $LASTEXITCODE"
  }
  & $light.Source -nologo -out $msiOut $obj
  if ($LASTEXITCODE -ne 0) {
    throw "light falhou com código $LASTEXITCODE"
  }
}

if (-not (Test-Path $msiOut)) {
  throw "MSI não foi gerado em $msiOut"
}

Write-Host "MSI gerado: $msiOut"
Write-Host "Sem assinatura Authenticode. Sem drivers. Não é certificação de hardware."
exit 0

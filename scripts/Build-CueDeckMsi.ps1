#Requires -Version 5.1
<#
.SYNOPSIS
  Constrói o MSI do CueDeck a partir do pacote portátil, se o WiX existir.

.DESCRIPTION
  Exige o folder portátil (Package-CueDeckPortable.ps1). Se o WiX não estiver
  no PATH, sai com código 2 e mensagem clara — não inventa um MSI vazio.
  Com candle/light (WiX v3) ou wix (v4+), compila packaging/CueDeck.wxs.
  ProductVersion (WiX) = base SemVer (0.9.0). Display/nome do MSI usam a versão
  completa derivada do Git (0.9.0+N) via Get-CueDeckVersion.ps1.
  Não assina Authenticode. Não instala drivers.
#>
param(
  [string]$PortableDir = "$PSScriptRoot\..\dist\CueDeck-portable",
  [string]$OutDir = "$PSScriptRoot\..\dist",
  [string]$WxsPath = "$PSScriptRoot\..\packaging\CueDeck.wxs",
  # Preferir a pasta do preset Release (ficheiros cuedeck_version_*.txt).
  [string]$BuildDir = "$PSScriptRoot\..\build\windows-msvc-release"
)

$ErrorActionPreference = "Stop"
$PortableDir = (Resolve-Path $PortableDir).Path
$WxsPath = (Resolve-Path $WxsPath).Path

# Pré-flight encoding (falha o release se houver mojibake).
& "$PSScriptRoot\Test-CueDeckEncoding.ps1" -RepoRoot (Resolve-Path "$PSScriptRoot\..").Path
if ($LASTEXITCODE -ne 0) {
  throw "Test-CueDeckEncoding falhou — corrija mojibake antes do MSI."
}

$ProductVersion = & "$PSScriptRoot\Get-CueDeckVersion.ps1" -BuildDir $BuildDir -BaseOnly
$DisplayVersion = & "$PSScriptRoot\Get-CueDeckVersion.ps1" -BuildDir $BuildDir
if ($ProductVersion -notmatch '^\d+\.\d+\.\d+$') {
  throw "Versão base inválida (semver major.minor.patch esperado): $ProductVersion"
}

if (-not (Test-Path (Join-Path $PortableDir "CueDeck.exe"))) {
  throw "Pacote portátil em falta. Corra primeiro Package-CueDeckPortable.ps1."
}

foreach ($required in @("LICENSE", "LEIA-ME.txt")) {
  if (-not (Test-Path (Join-Path $PortableDir $required))) {
    throw "Ficheiro obrigatório em falta no portátil: $required"
  }
}

# Ícone dos atalhos (tabela Icon + File CueDeck.ico). Sem isto o light/ICE50 falha ou o atalho fica sem ícone.
$icoInPortable = Join-Path $PortableDir "CueDeck.ico"
$icoRepo = Join-Path $PSScriptRoot "..\docs\CueDeck_Logo_Pads\ICO\CueDeck.ico"
if (-not (Test-Path $icoInPortable)) {
  if (-not (Test-Path $icoRepo)) {
    throw "CueDeck.ico em falta. Esperado em $icoInPortable ou $icoRepo"
  }
  Copy-Item -LiteralPath (Resolve-Path $icoRepo).Path -Destination $icoInPortable -Force
  Write-Host "Copiado CueDeck.ico para o pacote portátil: $icoInPortable"
}
Write-Host "Icon SourceFile (absoluto): $((Resolve-Path $icoInPortable).Path)"

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$msiFileStem = ("CueDeck-" + ($DisplayVersion -replace '[^0-9A-Za-z.+_-]', '_')) + "-x64"
$msiOut = Join-Path $OutDir "$msiFileStem.msi"

# CueDeck.wxs usa schema WiX v3 (2006/wi). Preferir candle/light 3.14.
$wix3Bin = "C:\Program Files (x86)\WiX Toolset v3.14\bin"
$candlePath = Join-Path $wix3Bin "candle.exe"
$lightPath = Join-Path $wix3Bin "light.exe"
$candle = Get-Command candle -ErrorAction SilentlyContinue
$light = Get-Command light -ErrorAction SilentlyContinue
$wix = Get-Command wix -ErrorAction SilentlyContinue

if (Test-Path $candlePath) { $candleExe = $candlePath }
elseif ($candle) { $candleExe = $candle.Source }
else { $candleExe = $null }

if (Test-Path $lightPath) { $lightExe = $lightPath }
elseif ($light) { $lightExe = $light.Source }
else { $lightExe = $null }

$useV3 = ($candleExe -and $lightExe)
$wxsIsV3 = (Select-String -Path $WxsPath -Pattern 'schemas\.microsoft\.com/wix/2006/wi' -Quiet)

if (-not $useV3 -and -not $wix) {
  Write-Host "WiX não está instalado neste PATH."
  Write-Host "O CueDeck overnight entrega o folder portátil, não um MSI."
  Write-Host "Ver docs/research/praticas-msi-wix.md e packaging/CueDeck.wxs."
  exit 2
}

Write-Host "Versão do produto (WiX): $ProductVersion"
Write-Host "Versão de display (Git): $DisplayVersion"

# License.rtf ao lado do .wxs (WixUI_Minimal).
$licenseRtf = Join-Path (Split-Path $WxsPath -Parent) "License.rtf"
if (-not (Test-Path $licenseRtf)) {
  throw "License.rtf em falta para WixUI_Minimal: $licenseRtf"
}

if ($useV3 -and $wxsIsV3) {
  $obj = Join-Path $OutDir "CueDeck.wixobj"
  Write-Host "WiX v3 (candle/light) detectado. A compilar $WxsPath ..."
  Push-Location (Split-Path $WxsPath -Parent)
  try {
    & $candleExe -nologo -arch x64 "-dPortableDir=$PortableDir" "-dProductVersion=$ProductVersion" -ext WixUIExtension -out $obj $WxsPath
    if ($LASTEXITCODE -ne 0) {
      throw "candle falhou com código $LASTEXITCODE"
    }
    & $lightExe -nologo -ext WixUIExtension -cultures:en-us -out $msiOut $obj
    if ($LASTEXITCODE -ne 0) {
      throw "light falhou com código $LASTEXITCODE"
    }
  } finally {
    Pop-Location
  }
} elseif ($wix) {
  Write-Host "WiX CLI detectado. A compilar $WxsPath ..."
  & $wix.Source build $WxsPath -d PortableDir="$PortableDir" -d ProductVersion="$ProductVersion" -o $msiOut
  if ($LASTEXITCODE -ne 0) {
    throw "wix build falhou com código $LASTEXITCODE"
  }
} else {
  Write-Host "candle/light incompletos e sem wix CLI."
  exit 2
}

if (-not (Test-Path $msiOut)) {
  throw "MSI não foi gerado em $msiOut"
}

Write-Host "MSI gerado: $msiOut"
Write-Host "Sem assinatura Authenticode. Sem drivers. Não é certificação de hardware."
exit 0

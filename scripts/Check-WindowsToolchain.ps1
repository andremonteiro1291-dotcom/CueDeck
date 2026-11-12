# Relatório honesto da toolchain Windows para CueDeck (sem inventar WiX/hardware).
$ErrorActionPreference = "Continue"
$root = Split-Path -Parent $PSScriptRoot
Write-Host "CueDeck toolchain check — $(Get-Date -Format 'yyyy-MM-dd HH:mm')"
Write-Host "Root: $root"
Write-Host ""

function Test-Cmd([string]$Name) {
  $cmd = Get-Command $Name -ErrorAction SilentlyContinue
  if ($null -eq $cmd) {
    Write-Host "[falta] $Name (PATH)"
    return $false
  }
  Write-Host "[ok]    $Name → $($cmd.Source)"
  return $true
}

$hasCmake = Test-Cmd "cmake"
$hasCtest = Test-Cmd "ctest"
$hasCl = Test-Cmd "cl"
$hasCandle = Test-Cmd "candle"
$hasLight = Test-Cmd "light"
$hasGit = Test-Cmd "git"

# MSVC instalado mas fora do PATH (preset CMake VS ainda pode funcionar).
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$msvcInstalled = $false
if (Test-Path $vswhere) {
  $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
  if ($vsPath) {
    $msvcInstalled = $true
    Write-Host "[ok]    MSVC (vswhere) → $vsPath"
  }
  else {
    Write-Host "[falta] MSVC x64 tools (vswhere sem VC.Tools.x86.x64)"
  }
}
else {
  Write-Host "[info]  vswhere ausente — não dá para confirmar MSVC fora do PATH"
}

# WiX v3/v4 em pastas típicas (ainda sem fingir MSI pronto).
$wixCandidates = @(
  "${env:ProgramFiles(x86)}\WiX Toolset v3.14\bin\candle.exe",
  "${env:ProgramFiles}\WiX Toolset v3.14\bin\candle.exe",
  "${env:ProgramFiles}\WiX Toolset v4\bin\wix.exe",
  "${env:LocalAppData}\Programs\WixToolset\bin\wix.exe"
)
$wixFound = $false
foreach ($c in $wixCandidates) {
  if (Test-Path $c) {
    Write-Host "[ok]    WiX (disco) → $c"
    $wixFound = $true
    break
  }
}
if (-not $wixFound -and -not $hasCandle) {
  Write-Host "[falta] WiX no PATH e pastas típicas"
}

Write-Host ""
if (-not $hasCmake -or -not $hasCtest) {
  Write-Host "CMake/CTest em falta: configure o Visual Studio / kit C++."
}
elseif ($hasCl) {
  Write-Host "Build C++: cl no PATH — shell pronto para compile directo."
}
elseif ($msvcInstalled) {
  Write-Host "Build C++: MSVC instalado; cl fora do PATH → use preset CMake ou 'x64 Native Tools'."
}
else {
  Write-Host "Build C++: MSVC não confirmado neste PC."
}

if ($hasCandle -and $hasLight) {
  Write-Host "WiX no PATH → Build-CueDeckMsi.ps1 pode tentar MSI (sem Authenticode automático)."
}
elseif ($wixFound) {
  Write-Host "WiX no disco mas fora do PATH → acrescentar ao PATH ou ajustar o script MSI."
}
else {
  Write-Host "WiX ausente → Build-CueDeckMsi.ps1 deve sair com código 2 (honesto)."
}

Write-Host ""
# HEAD e artefacto Release — só informação; não corre testes.
$gitDir = Join-Path $root ".git"
if ((Test-Path $gitDir) -and $hasGit) {
  Push-Location $root
  try {
    $head = (& git rev-parse --short HEAD 2>$null)
    $branch = (& git rev-parse --abbrev-ref HEAD 2>$null)
    if ($head) { Write-Host "[info]  git HEAD $head ($branch)" }
  }
  finally { Pop-Location }
}
$exe = Join-Path $root "build\windows-msvc-release\CueDeck_artefacts\Release\CueDeck.exe"
if (Test-Path $exe) {
  $info = Get-Item $exe
  Write-Host ("[info]  CueDeck.exe Release → {0:yyyy-MM-dd HH:mm} ({1:N0} bytes)" -f $info.LastWriteTime, $info.Length)
}
else {
  Write-Host "[info]  CueDeck.exe Release ainda não gerado neste preset"
}
$portable = Join-Path $root "dist\CueDeck-portable\CueDeck.exe"
if (Test-Path $portable) {
  Write-Host "[info]  Pacote portátil presente em dist\CueDeck-portable"
}
else {
  Write-Host "[info]  Pacote portátil ausente (correr Package-CueDeckPortable.ps1)"
}

Write-Host ""
Write-Host "Este script não certifica hardware ASIO/WASAPI nem 128 vozes."
exit 0

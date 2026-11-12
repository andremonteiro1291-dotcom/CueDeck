# Relatório honesto da toolchain Windows para CueDeck (sem inventar WiX/hardware).
$ErrorActionPreference = "Continue"
$root = Split-Path -Parent $PSScriptRoot
Write-Host "CueDeck toolchain check — $(Get-Date -Format 'yyyy-MM-dd HH:mm')"
Write-Host "Root: $root"
Write-Host ""

function Test-Cmd([string]$Name) {
  $cmd = Get-Command $Name -ErrorAction SilentlyContinue
  if ($null -eq $cmd) {
    Write-Host "[falta] $Name"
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

Write-Host ""
if (-not $hasCmake -or -not $hasCtest) {
  Write-Host "CMake/CTest em falta: configure o Visual Studio / kit C++."
}
elseif (-not $hasCl) {
  Write-Host "cl.exe não está no PATH deste shell (abra 'x64 Native Tools' ou use o preset CMake)."
}
else {
  Write-Host "Build C++: parece utilizável neste shell."
}

if (-not $hasCandle -or -not $hasLight) {
  Write-Host "WiX (candle/light) ausente no PATH → Build-CueDeckMsi.ps1 deve sair com código 2 (honesto)."
}
else {
  Write-Host "WiX encontrado → MSI pode ser tentado (ainda sem assinatura automática)."
}

Write-Host ""
Write-Host "Este script não certifica hardware ASIO/WASAPI nem 128 vozes."
exit 0

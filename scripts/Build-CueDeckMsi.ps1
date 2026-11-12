#Requires -Version 5.1
<#
.SYNOPSIS
  Stub honesto para MSI: exige WiX e o pacote portátil já gerado.

.DESCRIPTION
  Não inventa um MSI. Se o WiX não estiver no PATH, sai com mensagem clara.
  Quando o WiX existir, a próxima iteração acrescenta o .wxs real.
#>
param(
  [string]$PortableDir = "$PSScriptRoot\..\dist\CueDeck-portable"
)

$ErrorActionPreference = "Stop"

if (-not (Test-Path (Join-Path $PortableDir "CueDeck.exe"))) {
  throw "Pacote portátil em falta. Corra primeiro Package-CueDeckPortable.ps1."
}

$wix = Get-Command wix -ErrorAction SilentlyContinue
$candle = Get-Command candle -ErrorAction SilentlyContinue
if (-not $wix -and -not $candle) {
  Write-Host "WiX não está instalado neste PATH."
  Write-Host "O CueDeck overnight entrega o folder portátil, não um MSI."
  Write-Host "Ver docs/research/praticas-msi-wix.md."
  exit 2
}

Write-Host "WiX detectado, mas o .wxs do CueDeck ainda não está escrito."
Write-Host "Não se gera MSI nesta iteração (decisão honesta)."
exit 3

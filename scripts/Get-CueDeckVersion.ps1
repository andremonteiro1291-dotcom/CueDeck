#Requires -Version 5.1
<#
.SYNOPSIS
  Obtém a versão CueDeck derivada do Git (mesma regra do CMake).

.DESCRIPTION
  Preferência: ficheiros gerados em build/ (cuedeck_version_*.txt).
  Senão: `git describe --tags --long --match v[0-9]*`.
  Fallback: 0.9.0.

  Saída (por omissão): versão completa (ex. 0.9.0 ou 0.9.0+3).
  -BaseOnly: só major.minor.patch (WiX ProductVersion).
#>
param(
  [string]$RepoRoot = "$PSScriptRoot\..",
  [string]$BuildDir = "$PSScriptRoot\..\build",
  [switch]$BaseOnly
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path $RepoRoot).Path

function ConvertFrom-GitDescribe([string]$Describe) {
  if ($Describe -match '^v([0-9]+\.[0-9]+\.[0-9]+)-([0-9]+)-g[0-9a-fA-F]+(-dirty)?$') {
    $base = $Matches[1]
    $n = [int]$Matches[2]
    $dirty = [string]$Matches[3] -eq '-dirty'
    $full = if ($n -eq 0) { $base } else { "$base+$n" }
    if ($dirty) {
      if ($full -match '\+') { $full = "$full.dirty" } else { $full = "$full+dirty" }
    }
    return @{ Base = $base; Full = $full }
  }
  return $null
}

$baseFile = Join-Path $BuildDir "cuedeck_version_base.txt"
$fullFile = Join-Path $BuildDir "cuedeck_version_full.txt"
if ((Test-Path $baseFile) -and (Test-Path $fullFile)) {
  $base = (Get-Content $baseFile -Raw).Trim()
  $full = (Get-Content $fullFile -Raw).Trim()
  if ($BaseOnly) { return $base }
  return $full
}

$git = Get-Command git -ErrorAction SilentlyContinue
if ($git) {
  Push-Location $RepoRoot
  try {
    $describe = & git describe --tags --long --match "v[0-9]*" --dirty 2>$null
    if ($LASTEXITCODE -eq 0 -and $describe) {
      $parsed = ConvertFrom-GitDescribe $describe.Trim()
      if ($parsed) {
        if ($BaseOnly) { return $parsed.Base }
        return $parsed.Full
      }
    }
  } finally {
    Pop-Location
  }
}

if ($BaseOnly) { return "0.9.0" }
return "0.9.0"

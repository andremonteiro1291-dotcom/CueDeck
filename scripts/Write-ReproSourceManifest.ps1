#Requires -Version 5.1
<#
.SYNOPSIS
  Manifesto de reprodutibilidade da árvore de fontes CueDeck (M7).

.DESCRIPTION
  Não cria um tarball completo. Escreve um manifesto com pins CMake/JUCE,
  hashes de ficheiros-chave e aviso AGPL. Para um pacote fonte completo,
  o operador arquiva o git clone limpo.
#>
param(
  [string]$OutFile = "$PSScriptRoot\..\dist\CueDeck-source-manifest.md"
)

$ErrorActionPreference = "Stop"
$root = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
New-Item -ItemType Directory -Force -Path (Split-Path $OutFile) | Out-Null

function Get-FileSha256([string]$path) {
  if (-not (Test-Path $path)) { return "(em falta)" }
  return (Get-FileHash -Algorithm SHA256 -Path $path).Hash
}

$cmake = Join-Path $root "CMakeLists.txt"
$license = Join-Path $root "LICENSE"
$juceTag = "9.0.5"
$juceCommit = "d60b7a78030661574a615b586d9325ba7a7fa7dd"

$gitHead = "(sem git)"
Push-Location $root
try {
  $gitHead = (git rev-parse HEAD 2>$null)
  if (-not $gitHead) { $gitHead = "(sem git)" }
} finally {
  Pop-Location
}

@"
# Manifesto fonte — CueDeck (reprodutibilidade)

Gerado: $(Get-Date -Format "yyyy-MM-dd HH:mm")
Git HEAD: $gitHead

## Pins

- JUCE git tag: $juceTag
- JUCE commit: $juceCommit
- CMake mínimo: 3.28
- C++: 20
- Preset: windows-msvc-release
- Licença: AGPLv3

## Hashes (amostra)

- CMakeLists.txt: $(Get-FileSha256 $cmake)
- LICENSE: $(Get-FileSha256 $license)

## Como reproduzir o binário

1. ``git clone`` / checkout do HEAD acima.
2. ``cmake --preset windows-msvc-release``
3. ``cmake --build --preset windows-msvc-release --config Release``
4. ``ctest --preset windows-msvc-release``

FetchContent descarrega o JUCE pinado. Sem telemetria. Sem certificação de hardware.
Este manifesto **não** substitui um arquivo fonte completo com todos os ficheiros.
"@ | Set-Content -Path $OutFile -Encoding UTF8

Write-Host "Manifesto: $OutFile"

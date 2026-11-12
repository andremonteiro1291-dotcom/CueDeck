#Requires -Version 5.1
<#
.SYNOPSIS
  Relatório honesto do que o pacote portátil inclui vs media externa.

.DESCRIPTION
  Não copia media absoluta de projectos do utilizador. Lista o que está em
  assets/demo no portátil e lembra que caminhos absolutos ficam externos
  (prompt M7). Sem redistribuir VST de terceiros.
#>
param(
  [string]$PortableDir = "$PSScriptRoot\..\dist\CueDeck-portable",
  [string]$ProjectJson = ""
)

$ErrorActionPreference = "Stop"
if (-not (Test-Path (Join-Path $PortableDir "CueDeck.exe"))) {
  throw "Pacote portátil em falta. Corra Package-CueDeckPortable.ps1."
}

$demoDir = Join-Path $PortableDir "assets\demo"
$included = @()
if (Test-Path $demoDir) {
  $included = Get-ChildItem $demoDir -File | ForEach-Object { "assets/demo/$($_.Name)" }
}

$external = @()
if ($ProjectJson -and (Test-Path $ProjectJson)) {
  $raw = Get-Content $ProjectJson -Raw -Encoding UTF8
  # Heurística: caminhos absolutos Windows no JSON (não parse completo).
  $matches = [regex]::Matches($raw, '(?i)"mediaPath"\s*:\s*"([^"]+)"')
  foreach ($m in $matches) {
    $p = $m.Groups[1].Value -replace '\\/', '/'
    if ($p -match '^[A-Za-z]:' -or $p.StartsWith('\\\\')) {
      $external += $p
    }
  }
}

$report = Join-Path $PortableDir "media-report.md"
@"
# Relatório de media — pacote portátil CueDeck

Gerado: $(Get-Date -Format "yyyy-MM-dd HH:mm")

## Incluído neste folder

$(if ($included.Count -eq 0) { "- (nenhum ficheiro em assets/demo)" } else { ($included | ForEach-Object { "- $_" }) -join "`n" })

## Externo (não copiado)

$(if ($external.Count -eq 0) { "- Nenhum ``mediaPath`` absoluto encontrado no JSON fornecido (ou nenhum JSON passado)." } else { ($external | Select-Object -Unique | ForEach-Object { "- $_" }) -join "`n" })

## Notas

- Plugins VST de terceiros **não** são redistribuídos.
- Caminhos relativos seguros resolvem sob o root do CueDeck / pasta do projecto.
- Este relatório não é certificação de hardware nem de completude do espectáculo.
"@ | Set-Content -Path $report -Encoding UTF8

Write-Host "Relatório: $report"

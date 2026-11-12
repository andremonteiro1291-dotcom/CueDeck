#Requires -Version 5.1
<#
.SYNOPSIS
  Modelo de relatório para o perfil de carga de vozes do CueDeck.

.DESCRIPTION
  Não altera CUEDECK_MAX_VOICES. Não afirma 128 vozes. Gera um ficheiro de
  relatório com os campos obrigatórios do prompt (máquina, driver, buffer,
  xruns, CPU). Opcionalmente corre o teste voice_pool_limit e anexa o resultado
  (capacidade do tecto compilado — não é ensaio de 4 h nem medição de xruns).

  Uso típico:
    .\scripts\Run-VoiceLoadProfile.ps1 -Voices 16 -Buffer 256 -SampleRate 48000
    .\scripts\Run-VoiceLoadProfile.ps1 -RunPoolTest
#>
param(
  [int]$Voices = 16,
  [int]$Buffer = 256,
  [int]$SampleRate = 48000,
  [string]$OutDir = "$PSScriptRoot\..\docs\reports",
  [switch]$RunPoolTest
)

$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$outFile = Join-Path $OutDir "voice-load-$stamp.md"
$os = [System.Environment]::OSVersion.VersionString
$machine = $env:COMPUTERNAME
$cpu = (Get-CimInstance Win32_Processor | Select-Object -First 1 -ExpandProperty Name)

$poolSection = @"
## Teste automático do pool (opcional)

Não corrido nesta invocação. Use ``-RunPoolTest`` para anexar ``voice_pool_limit``.
Este teste confirma o tecto compilado; **não** mede CPU RT, xruns nem 4 h contínuas.
"@

if ($RunPoolTest) {
  $ctest = Get-Command ctest -ErrorAction SilentlyContinue
  if (-not $ctest) {
    $poolSection = @"
## Teste automático do pool

``ctest`` não está no PATH. Compile com o preset ``windows-msvc-release`` e volte a correr com ``-RunPoolTest``.
"@
  } else {
    $presetDir = Join-Path $PSScriptRoot "..\build\windows-msvc-release"
    Push-Location (Join-Path $PSScriptRoot "..")
    try {
      $log = & ctest --preset windows-msvc-release -R voice_pool_limit --output-on-failure 2>&1 | Out-String
      $code = $LASTEXITCODE
    } finally {
      Pop-Location
    }
    $poolSection = @"
## Teste automático do pool (``voice_pool_limit``)

Exit code: $code
Preset: windows-msvc-release
Nota: confirma o tecto compilado; **não** substitui o ensaio físico abaixo.

``````
$($log.Trim())
``````
"@
  }
}

@"
# Perfil de carga de vozes — CueDeck

Data: $(Get-Date -Format "yyyy-MM-dd HH:mm")
Máquina: $machine
Windows: $os
CPU: $cpu

## Pedido deste ensaio

- Vozes pedidas: $Voices (o tecto compilado de omissão é 16)
- Sample rate: $SampleRate Hz
- Buffer: $Buffer amostras
- Masters: (preencher)
- Envios por voz: (preencher; pior caso vs 1–2 envios)
- Backend / driver / dispositivo: (preencher; sem auto-fallback)
- Plugins: nenhum neste perfil (perfil com plugins é ficheiro separado)

$poolSection

## Medições (preencher após ensaio)

- Tempo máximo do callback (ms):
- Percentil alto do callback (ms):
- Média AudioDeviceManager::getCpuUsage:
- Xruns / falhas do dispositivo:
- Memória pico (MB):
- Duração do ensaio contínuo:
- Gravação de masters ligada: sim/não
- LTC ligado: sim/não

## Conclusão

- [ ] O tecto compilado pode subir para $Voices neste PC e driver
- [ ] Manter 16; este ensaio não justifica o aumento
- Offline render **não** substitui este perfil

Não publicar «128 vozes» sem os campos de medição preenchidos no mesmo PC.
"@ | Set-Content -Path $outFile -Encoding UTF8

Write-Host "Relatório criado: $outFile"
Write-Host "Este script não altera CUEDECK_MAX_VOICES nem certifica hardware."

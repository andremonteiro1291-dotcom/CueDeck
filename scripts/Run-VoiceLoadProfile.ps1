#Requires -Version 5.1
<#
.SYNOPSIS
  Modelo de relatório para o perfil de carga de vozes do CueDeck.

.DESCRIPTION
  Não altera CUEDECK_MAX_VOICES. Não afirma 128 vozes. Gera um ficheiro de
  relatório com os campos obrigatórios do prompt (máquina, driver, buffer,
  xruns, CPU). O operador preenche as medições após um ensaio real.

  Uso típico:
    .\scripts\Run-VoiceLoadProfile.ps1 -Voices 16 -Buffer 256 -SampleRate 48000
#>
param(
  [int]$Voices = 16,
  [int]$Buffer = 256,
  [int]$SampleRate = 48000,
  [string]$OutDir = "$PSScriptRoot\..\docs\reports"
)

$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null

$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$outFile = Join-Path $OutDir "voice-load-$stamp.md"
$os = [System.Environment]::OSVersion.VersionString
$machine = $env:COMPUTERNAME
$cpu = (Get-CimInstance Win32_Processor | Select-Object -First 1 -ExpandProperty Name)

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

Não publicar «128 vozes» sem os campos acima preenchidos no mesmo PC.
"@ | Set-Content -Path $outFile -Encoding UTF8

Write-Host "Relatório criado: $outFile"
Write-Host "Este script não corre o motor nem altera CUEDECK_MAX_VOICES."

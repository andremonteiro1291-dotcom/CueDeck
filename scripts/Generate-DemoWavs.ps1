# Gera fixtures WAV 48 kHz estéreo 16-bit distintos para CueDeck.
param(
  [string]$OutDir = (Join-Path $PSScriptRoot "..\assets\demo")
)

$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$sr = 48000

function Write-PcmWav([string]$Path, [float[]]$Left, [float[]]$Right) {
  $n = $Left.Length
  $dataBytes = $n * 2 * 2
  $ms = New-Object System.IO.MemoryStream
  $bw = New-Object System.IO.BinaryWriter($ms)
  $bw.Write([Text.Encoding]::ASCII.GetBytes("RIFF"))
  $bw.Write([int](36 + $dataBytes))
  $bw.Write([Text.Encoding]::ASCII.GetBytes("WAVE"))
  $bw.Write([Text.Encoding]::ASCII.GetBytes("fmt "))
  $bw.Write([int]16)
  $bw.Write([int16]1)
  $bw.Write([int16]2)
  $bw.Write([int]$sr)
  $bw.Write([int]($sr * 2 * 2))
  $bw.Write([int16]4)
  $bw.Write([int16]16)
  $bw.Write([Text.Encoding]::ASCII.GetBytes("data"))
  $bw.Write([int]$dataBytes)
  for ($i = 0; $i -lt $n; $i++) {
    $bw.Write([int16]([math]::Max(-32768, [math]::Min(32767, [int]($Left[$i] * 32767)))))
    $bw.Write([int16]([math]::Max(-32768, [math]::Min(32767, [int]($Right[$i] * 32767)))))
  }
  $bw.Flush()
  [IO.File]::WriteAllBytes($Path, $ms.ToArray())
  $bw.Dispose(); $ms.Dispose()
}

function Gen-Tone([double]$Hz, [double]$Sec, [double]$Gain = 0.22) {
  $n = [int]($Sec * $sr)
  $L = New-Object 'float[]' $n
  $R = New-Object 'float[]' $n
  for ($i = 0; $i -lt $n; $i++) {
    $env = 1.0
    $attack = [math]::Min(1.0, $i / ($sr * 0.02))
    $release = [math]::Min(1.0, ($n - $i) / ($sr * 0.08))
    $env = [math]::Min($attack, $release)
    $s = [math]::Sin(2.0 * [math]::PI * $Hz * $i / $sr) * $Gain * $env
    $L[$i] = [float]$s
    $R[$i] = [float]$s
  }
  ,@($L, $R)
}

function Gen-Chord([double[]]$Hzs, [double]$Sec, [double]$Gain = 0.12) {
  $n = [int]($Sec * $sr)
  $L = New-Object 'float[]' $n
  $R = New-Object 'float[]' $n
  for ($i = 0; $i -lt $n; $i++) {
    $env = [math]::Min([math]::Min(1.0, $i / ($sr * 0.05)), [math]::Min(1.0, ($n - $i) / ($sr * 0.2)))
    $s = 0.0
    foreach ($h in $Hzs) { $s += [math]::Sin(2.0 * [math]::PI * $h * $i / $sr) }
    $s = ($s / $Hzs.Length) * $Gain * $env
    $L[$i] = [float]$s
    $R[$i] = [float]($s * 0.95)
  }
  ,@($L, $R)
}

function Gen-NoiseBed([double]$Sec, [double]$Gain = 0.08) {
  $n = [int]($Sec * $sr)
  $L = New-Object 'float[]' $n
  $R = New-Object 'float[]' $n
  $rnd = [Random]::new(42)
  $lp = 0.0
  for ($i = 0; $i -lt $n; $i++) {
    $w = ($rnd.NextDouble() * 2.0 - 1.0)
    $lp = $lp * 0.95 + $w * 0.05
    $env = [math]::Min(1.0, $i / ($sr * 0.5)) * [math]::Min(1.0, ($n - $i) / ($sr * 0.5))
    $L[$i] = [float]($lp * $Gain * $env)
    $R[$i] = [float](($lp * 0.7 + $w * 0.02) * $Gain * $env)
  }
  ,@($L, $R)
}

function Gen-Sweep([double]$F0, [double]$F1, [double]$Sec, [double]$Gain = 0.18) {
  $n = [int]($Sec * $sr)
  $L = New-Object 'float[]' $n
  $R = New-Object 'float[]' $n
  $phase = 0.0
  for ($i = 0; $i -lt $n; $i++) {
    $t = $i / [double]$n
    $hz = $F0 + ($F1 - $F0) * $t
    $phase += 2.0 * [math]::PI * $hz / $sr
    $env = [math]::Min(1.0, $i / ($sr * 0.01)) * [math]::Min(1.0, ($n - $i) / ($sr * 0.05))
    $s = [math]::Sin($phase) * $Gain * $env
    $L[$i] = [float]$s
    $R[$i] = [float]$s
  }
  ,@($L, $R)
}

function Gen-Click([double]$Sec = 0.12) {
  $n = [int]($Sec * $sr)
  $L = New-Object 'float[]' $n
  $R = New-Object 'float[]' $n
  for ($i = 0; $i -lt $n; $i++) {
    $env = [math]::Exp(-$i / ($sr * 0.015))
    $s = [math]::Sin(2.0 * [math]::PI * 1200.0 * $i / $sr) * 0.45 * $env
    $L[$i] = [float]$s
    $R[$i] = [float]$s
  }
  ,@($L, $R)
}

$map = @{
  "sine_440.wav"     = (Gen-Tone 440 1.0)
  "ambiente_sala.wav"= (Gen-NoiseBed 8.0 0.1)
  "abertura.wav"     = (Gen-Chord @(261.63, 329.63, 392.0) 6.0 0.14)
  "voz_apresentacao.wav" = (Gen-Tone 220 4.0 0.2)
  "cena_entrada.wav" = (Gen-Sweep 180 720 5.0)
  "tema_principal.wav" = (Gen-Chord @(196.0, 246.94, 293.66, 392.0) 10.0 0.11)
  "saida_cena.wav"   = (Gen-Sweep 600 120 4.0 0.16)
  "chuva.wav"        = (Gen-NoiseBed 6.0 0.09)
  "vento.wav"        = (Gen-NoiseBed 5.0 0.07)
  "stinger.wav"      = (Gen-Sweep 800 200 1.2 0.25)
  "hit.wav"          = (Gen-Click 0.25)
  "aplauso.wav"      = (Gen-NoiseBed 3.5 0.12)
  "tema_a.wav"       = (Gen-Chord @(293.66, 369.99, 440.0) 5.0 0.13)
  "tema_b.wav"       = (Gen-Chord @(246.94, 311.13, 369.99) 5.0 0.13)
  "transicao.wav"    = (Gen-Sweep 300 900 2.0 0.15)
  "click_guia.wav"   = (Gen-Click 0.08)
}

foreach ($kv in $map.GetEnumerator()) {
  $path = Join-Path $OutDir $kv.Key
  Write-PcmWav $path $kv.Value[0] $kv.Value[1]
  Write-Host "OK $($kv.Key)"
}

Write-Host "Demo WAVs em $OutDir"

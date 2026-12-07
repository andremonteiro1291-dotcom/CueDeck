#Requires -Version 5.1
param(
  [string]$RepoRoot = "$PSScriptRoot\..",
  [switch]$Quiet
)
$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path $RepoRoot).Path

function Test-MojibakeText([string]$text) {
  $hits = New-Object System.Collections.Generic.List[string]
  for ($i = 0; $i -lt $text.Length - 1; $i++) {
    $c = [int][char]$text[$i]
    $n = [int][char]$text[$i + 1]
    if ($c -eq 0x00C3 -and $n -ge 0x80 -and $n -le 0xBF) {
      [void]$hits.Add(('U+00C3+U+{0:X4}' -f $n)); break
    }
  }
  for ($i = 0; $i -lt $text.Length - 1; $i++) {
    $c = [int][char]$text[$i]
    $n = [int][char]$text[$i + 1]
    if ($c -eq 0x00C2 -and $n -ge 0x80 -and $n -le 0xBF) {
      [void]$hits.Add(('U+00C2+U+{0:X4}' -f $n)); break
    }
  }
  for ($i = 0; $i -lt $text.Length - 2; $i++) {
    if ([int][char]$text[$i] -eq 0x00E2 -and [int][char]$text[$i + 1] -eq 0x20AC) {
      [void]$hits.Add('U+00E2+U+20AC'); break
    }
  }
  return $hits
}

$scanGlobs = @(
  'src\**\*.cpp', 'src\**\*.h', 'src\**\*.hpp',
  'locales\**\*.json',
  'docs\**\*.md', 'docs\**\*.html',
  'packaging\**\*.wxs', 'packaging\**\*.rtf', 'packaging\**\*.manifest',
  'scripts\**\*.ps1',
  'README.md', 'AGENTS.md', 'LICENSE'
)
$files = @()
foreach ($g in $scanGlobs) {
  $files += Get-ChildItem -Path (Join-Path $RepoRoot $g) -File -ErrorAction SilentlyContinue
}
$files = $files | Sort-Object FullName -Unique
$issues = New-Object System.Collections.Generic.List[string]

foreach ($file in $files) {
  $rel = $file.FullName.Substring($RepoRoot.Length).TrimStart('\', '/')
  $bytes = [System.IO.File]::ReadAllBytes($file.FullName)
  if ($bytes.Length -eq 0) { continue }
  if ($bytes.Length -ge 2 -and $bytes[0] -eq 0xFF -and $bytes[1] -eq 0xFE) { [void]$issues.Add("$rel`: UTF-16 LE BOM"); continue }
  if ($bytes.Length -ge 2 -and $bytes[0] -eq 0xFE -and $bytes[1] -eq 0xFF) { [void]$issues.Add("$rel`: UTF-16 BE BOM"); continue }
  $ext = $file.Extension.ToLowerInvariant()
  if ($ext -in @('.cpp', '.h', '.hpp', '.c', '.cc') -and $bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
    [void]$issues.Add("$rel`: UTF-8 BOM in C++ source")
  }
  $utf8 = New-Object System.Text.UTF8Encoding $false, $true
  try { $text = $utf8.GetString($bytes) } catch { [void]$issues.Add("$rel`: invalid UTF-8"); continue }
  $mj = Test-MojibakeText $text
  if ($mj.Count -gt 0) { [void]$issues.Add("$rel`: mojibake ($($mj -join ', '))") }
}

if (-not $Quiet) { Write-Host "Test-CueDeckEncoding: $($files.Count) files scanned." }
if ($issues.Count -gt 0) {
  Write-Host "FAIL: $($issues.Count) encoding issue(s):" -ForegroundColor Red
  $issues | ForEach-Object { Write-Host "  - $_" -ForegroundColor Red }
  exit 1
}
if (-not $Quiet) { Write-Host "OK: no mojibake / dangerous BOM." -ForegroundColor Green }
exit 0
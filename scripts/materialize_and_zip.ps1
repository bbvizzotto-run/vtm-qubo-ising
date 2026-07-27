param(
  [string]$OutputZip = ""
)

$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$KitRoot = Split-Path -Parent $ScriptDir

& (Join-Path $ScriptDir "bootstrap_vtm24.ps1")

$FullRoot = Join-Path $KitRoot "VTM-24.0-QUBO"
if (-not (Test-Path $FullRoot)) {
  throw "A árvore completa não foi criada em $FullRoot"
}

if ([string]::IsNullOrWhiteSpace($OutputZip)) {
  $OutputZip = Join-Path $KitRoot "VTM-24.0-QUBO-full-source.zip"
}
if (Test-Path $OutputZip) { Remove-Item $OutputZip -Force }

$Staging = Join-Path $env:TEMP ("vtm-qubo-package-" + [guid]::NewGuid().ToString())
New-Item -ItemType Directory -Path $Staging | Out-Null
try {
  $Target = Join-Path $Staging "VTM-24.0-QUBO"
  Copy-Item $FullRoot $Target -Recurse
  Get-ChildItem $Target -Recurse -Directory | Where-Object {
    $_.Name -in @("build", "results", "__pycache__", ".git")
  } | Sort-Object FullName -Descending | Remove-Item -Recurse -Force
  Compress-Archive -Path $Target -DestinationPath $OutputZip -CompressionLevel Optimal
}
finally {
  if (Test-Path $Staging) { Remove-Item $Staging -Recurse -Force }
}
Write-Host "Árvore completa compactada em: $OutputZip"

param(
  [Parameter(Mandatory=$true)][string]$InputYuv,
  [Parameter(Mandatory=$true)][int]$Width,
  [Parameter(Mandatory=$true)][int]$Height,
  [Parameter(Mandatory=$true)][int]$Fps,
  [Parameter(Mandatory=$true)][int]$Frames,
  [Parameter(Mandatory=$true)][int]$QP,
  [string]$VtmRoot = ""
)
$ErrorActionPreference = "Stop"
$KitRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
if ([string]::IsNullOrWhiteSpace($VtmRoot)) {
  if (Test-Path (Join-Path (Split-Path -Parent $KitRoot) "source/Lib/EncoderLib/IntraSearch.cpp")) {
    $VtmRoot = Split-Path -Parent $KitRoot
  } else {
    $VtmRoot = Join-Path $KitRoot "VTM-24.0-QUBO"
  }
}
$Encoder = Join-Path $VtmRoot "bin/EncoderAppStatic.exe"
if (!(Test-Path $Encoder)) { $Encoder = Join-Path $VtmRoot "build/bin/Release/EncoderAppStatic.exe" }
$Results = Join-Path $KitRoot "results/audit"; New-Item -ItemType Directory -Force $Results | Out-Null
$env:VTM_QUBO_ENABLE="1"; $env:VTM_QUBO_AUDIT_ONLY="1"; $env:VTM_QUBO_SOLVER="topl"
if (!$env:VTM_QUBO_K) { $env:VTM_QUBO_K="8" }; if (!$env:VTM_QUBO_L) { $env:VTM_QUBO_L="3" }
if (!$env:VTM_QUBO_BUDGET_US) { $env:VTM_QUBO_BUDGET_US="200" }
$env:VTM_QUBO_LOG = Join-Path $Results "list_audit_qp$QP.csv"
& $Encoder -c (Join-Path $VtmRoot "cfg/encoder_intra_vtm.cfg") -i $InputYuv -wdt $Width -hgt $Height -fr $Fps -f $Frames -q $QP -b (Join-Path $Results "list_audit_qp$QP.bin") -o "" 2>&1 | Tee-Object (Join-Path $Results "list_audit_qp$QP.log")
if ($LASTEXITCODE -ne 0) { throw "Encoder failed with exit code $LASTEXITCODE" }

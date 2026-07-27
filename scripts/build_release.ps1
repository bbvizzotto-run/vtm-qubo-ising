param([string]$VtmRoot = "")
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
if ([string]::IsNullOrWhiteSpace($VtmRoot)) {
  if (Test-Path (Join-Path (Split-Path -Parent $Root) "source/Lib/EncoderLib/IntraSearch.cpp")) { $VtmRoot = Split-Path -Parent $Root }
  else { $VtmRoot = Join-Path $Root "VTM-24.0-QUBO" }
}
cmake -S $VtmRoot -B (Join-Path $VtmRoot "build") -DCMAKE_BUILD_TYPE=Release
cmake --build (Join-Path $VtmRoot "build") --config Release --parallel

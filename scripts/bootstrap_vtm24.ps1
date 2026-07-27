param([string]$Destination = "")
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
if ([string]::IsNullOrWhiteSpace($Destination)) { $Destination = Join-Path $Root "VTM-24.0-QUBO" }
if (Test-Path $Destination) { throw "Destination already exists: $Destination" }
$Temp = Join-Path ([System.IO.Path]::GetTempPath()) ("vtm24_" + [guid]::NewGuid())
New-Item -ItemType Directory -Path $Temp | Out-Null
try {
  $Zip = Join-Path $Temp "vtm.zip"
  $Url = "https://vcgit.hhi.fraunhofer.de/jvet/VVCSoftware_VTM/-/archive/VTM-24.0/VVCSoftware_VTM-VTM-24.0.zip"
  $MirrorUrl = "https://github.com/ruslahnq/vtm-vvc-clone/archive/ca331de230f27e0489df9d2fa6c006e2dcd2ed89.zip"
  Write-Host "Downloading pinned VTM-24.0 (official JVET archive)..."
  try { Invoke-WebRequest -Uri $Url -OutFile $Zip }
  catch {
    Write-Warning "Official host unavailable; using an exact GitHub mirror of commit ca331de230f27e0489df9d2fa6c006e2dcd2ed89."
    Invoke-WebRequest -Uri $MirrorUrl -OutFile $Zip
  }
  Expand-Archive -Path $Zip -DestinationPath (Join-Path $Temp "unpacked")
  $Source = Get-ChildItem (Join-Path $Temp "unpacked") -Directory | Select-Object -First 1
  Copy-Item -Recurse $Source.FullName $Destination
  python (Join-Path $Root "scripts/apply_overlay.py") $Destination
  $Repro = Join-Path $Destination "qubo-repro"; New-Item -ItemType Directory -Force $Repro | Out-Null
  foreach ($Name in @("scripts","experiments","docs","tests","patches")) { Copy-Item -Recurse (Join-Path $Root $Name) $Repro }
  Copy-Item (Join-Path $Root "README.md") (Join-Path $Destination "README_QUBO.md")
  foreach ($Name in @("CITATION.cff","LICENSE_NOTICE.md","UPSTREAM_VTM.txt")) { Copy-Item (Join-Path $Root $Name) $Repro }
  $WorkflowDir = Join-Path $Destination ".github/workflows"; New-Item -ItemType Directory -Force $WorkflowDir | Out-Null
  Copy-Item (Join-Path $Root "templates/full-tree-build.yml") (Join-Path $WorkflowDir "qubo-build.yml")
  Remove-Item -Recurse -Force (Join-Path $Repro "tests/build") -ErrorAction SilentlyContinue
  Write-Host "Complete GitHub-ready tree created at: $Destination"
} finally {
  Remove-Item -Recurse -Force $Temp -ErrorAction SilentlyContinue
}

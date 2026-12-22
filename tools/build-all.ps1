<#
.SYNOPSIS  Build the three testers, stage them, then build the launcher and its ISO.
.EXAMPLE   pwsh -File tools/build-all.ps1
           pwsh -File tools/build-all.ps1 -Clean     # rebuild everything from scratch
  Output: out/Release/XISO/InputTesters.iso (xemu) and out/dist/ (copy to the Xbox):
    default.xbe + Media\   launcher
    Gamepad\  Keyboard\  Mouse\   each with default.xbe + Media\
#>
param([switch]$Clean)
$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$rx = if ($env:RXDK) { $env:RXDK } else { Join-Path $env:ProgramData 'RXDK' }
$cli = Join-Path $rx 'tools\Rxdk.Cli.exe'

function Build($dir) {
    if ($Clean) { Remove-Item -Recurse -Force (Join-Path $dir 'out') -ErrorAction SilentlyContinue }
    Write-Host "==> build $dir"
    & $cli build --project-root $dir --configuration Release
    if ($LASTEXITCODE -ne 0) { throw "build failed: $dir" }
}

# Tester source folder -> folder name on the disc (must match launcher.cpp)
$testers = [ordered]@{ Gamepad = 'Gamepad'; DebugKeyboard = 'Keyboard'; DebugMouse = 'Mouse' }

# Staged at the project root: deployPaths keep their relative path on the disc.
foreach ($src in $testers.Keys) {
    $dir = Join-Path $Root "testers\$src"
    Build $dir
    $to = Join-Path $Root $testers[$src]
    Remove-Item -Recurse -Force $to -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force $to | Out-Null
    Copy-Item (Join-Path $dir "out\Release\$src.xbe") (Join-Path $to 'default.xbe')
    Copy-Item -Recurse (Join-Path $dir 'Media') (Join-Path $to 'Media')
}

# Rxdk.Cli reuses its staged deploy folder: start the launcher clean so the
# ISO always matches the staged folders.
Remove-Item -Recurse -Force (Join-Path $Root 'out\Release') -ErrorAction SilentlyContinue
Build $Root

# Plain folder copy for FTP to a real Xbox
$dist = Join-Path $Root 'out\dist'
Remove-Item -Recurse -Force $dist -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $dist | Out-Null
Copy-Item (Join-Path $Root 'out\Release\InputTesters.xbe') (Join-Path $dist 'default.xbe')
Copy-Item -Recurse (Join-Path $Root 'Media') (Join-Path $dist 'Media')
foreach ($n in $testers.Values) { Copy-Item -Recurse (Join-Path $Root $n) (Join-Path $dist $n) }
Write-Host "==> done: $(Join-Path $Root 'out\Release\XISO\InputTesters.iso') and $dist"
